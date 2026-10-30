#!/usr/bin/env python3
"""Disassemble one function, of the original or of one of our objects, with what each instruction refers to.

A library for tools/anno.py, tools/idiff.py and tools/switchcases.py. Both sides give a list of `Item`s: Thumb
instructions, and the words of the literal pools between them (from the `$t`/`$d` mapping symbols, so data isn't
decoded as code). Each item can carry a note:

- the original (`original(binary, name)`): PC-relative literals (`ldr rX, [pc]` ... `add rX, pc`) resolved to the
  GOT slot's symbol, a symbol or a string; `bl`/`blx`/tail-call targets resolved through the PLT; float constants
  loaded with `vldr`; strings and constants addressed with `adr`. Uses tools/elfmodel.py's cached model.
- our object (`ours(path, name)`): the relocation at each instruction or literal word (the symbol it names), and
  `vldr` constants from the function's own pool.
"""
import bisect
import os
import re
import struct
import sys

from capstone import CS_ARCH_ARM, CS_MODE_THUMB, Cs
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import elfmodel  # noqa: E402

_cs = Cs(CS_ARCH_ARM, CS_MODE_THUMB)

BRANCH = re.compile(r"^(b|bl|blx|b\.w|cbn?z|b(eq|ne|hs|lo|hi|ls|ge|lt|gt|le|mi|pl|vs|vc|cs|cc)(\.w)?)$")
PCLDR = re.compile(r"^(r\d+|sb|sl|fp|ip|lr), \[pc, #(-?0x[0-9a-f]+|-?\d+)\]$")
VLDR = re.compile(r"^([sd]\d+), \[pc, #(-?0x[0-9a-f]+|-?\d+)\]$")
ADDPC = re.compile(r"^(r\d+|sb|sl|fp|ip), pc$")
ADR = re.compile(r"^(r\d+|sb|sl|fp|ip|lr), (?:pc, )?#(0x[0-9a-f]+|\d+)$")


class Item:
    """One instruction (`mnemonic`, `op_str`) or one literal word (`mnemonic == '.word'`), at `offset` from the
    function's start (`addr` is its address in the original, or in the object's section)."""
    __slots__ = ("offset", "addr", "size", "mnemonic", "op_str", "note", "target")

    def __init__(self, offset, addr, size, mnemonic, op_str, note="", target=None):
        self.offset, self.addr, self.size, self.mnemonic, self.op_str, self.note, self.target = \
            offset, addr, size, mnemonic, op_str, note, target

    @property
    def text(self):
        return f"{self.mnemonic} {self.op_str}".strip()

    def is_branch(self):
        return bool(BRANCH.match(self.mnemonic))


def _decode(code, base, layout):
    """Items for `code` at address `base`; `layout` is [(start, end, 't'|'a'|'d')] in addresses."""
    out = []
    for s0, s1, kind in layout:
        if s1 <= s0:
            continue
        chunk = code[s0 - base:s1 - base]
        if kind == "d":
            for w in range(0, len(chunk), 4):
                b = chunk[w:w + 4]
                v = int.from_bytes(b, "little")
                out.append(Item(s0 + w - base, s0 + w, len(b), ".word", f"{v:#x}"))
            continue
        pos = 0
        while pos < len(chunk):
            for i in _cs.disasm(chunk[pos:], s0 + pos):
                out.append(Item(i.address - base, i.address, i.size, i.mnemonic, i.op_str))
                pos = i.address - s0 + i.size
            if pos < len(chunk):  # a halfword capstone can't decode: show it and carry on
                out.append(Item(s0 + pos - base, s0 + pos, 2, ".short",
                                f"{int.from_bytes(chunk[pos:pos + 2], 'little'):#x}"))
                pos += 2
    for it in out:
        if it.is_branch():
            m = re.search(r"#(-?0x[0-9a-f]+)$", it.op_str)
            if m:
                it.target = int(m.group(1), 16)
    return out


def _layout(start, end, marks):
    """Split [start, end) by mapping symbols `marks` ([(addr, kind)], sorted)."""
    addrs = [a for a, _ in marks]
    i = bisect.bisect_right(addrs, start) - 1
    kind = marks[i][1] if i >= 0 else "t"
    segs, pos = [], start
    for a, k in marks[i + 1:]:
        if a >= end:
            break
        if a > pos:
            segs.append((pos, a, kind))
        pos, kind = max(pos, a), k
    segs.append((pos, end, kind))
    return segs


def _printable(b):
    s = b.split(b"\0")[0]
    return s.decode() if s and all(32 <= c < 127 or c in (9, 10) for c in s) else None


class Original:
    """The linked library, through tools/elfmodel.py's cached model."""

    def __init__(self, binary):
        self.m = elfmodel.load(binary)
        syms = [(s.addr, s.size, s.name) for s in self.m.symtab
                if s.type in ("FUNC", "OBJECT") and s.name and s.shndx not in ("UND", "ABS")]
        syms.sort()
        self.syms, self.starts = syms, [s[0] for s in syms]
        self.funcs = {}
        for s in self.m.symtab:
            if s.type == "FUNC" and s.size and s.name not in self.funcs:
                self.funcs[s.name] = (s.addr, s.size)
        got = self.m.sec[".got"]
        self.got = {off: name for off, _, name, _ in self.m.relocs.get(".rel.dyn", []) if got.addr <= off < got.end}
        self.plt = self.m.plt_symbols()

    def symat(self, a):
        i = bisect.bisect_right(self.starts, a) - 1
        if i >= 0 and self.syms[i][0] <= a < self.syms[i][0] + max(self.syms[i][1], 1):
            off = a - self.syms[i][0]
            return self.syms[i][2] + (f"+{off:#x}" if off else "")
        return None

    def describe(self, a, depth=0):
        """A name for address `a`: a GOT slot's symbol, a symbol (+offset), a string, or section+offset."""
        sec = self.m.section_of(a)
        if sec is None:
            return None
        if sec.name == ".got":
            name = self.got.get(a)
            if name:
                return f"GOT->{name}"
            w = self.m.u32(a)
            return "GOT->" + ((self.describe(w, depth + 1) if depth < 2 else None) or f"{w:#x}")
        sym = self.symat(a)
        if "str" in sec.name or (sec.name == ".rodata" and not sym):
            s = _printable(self.m.read(a, 120))
            if s:
                return repr(s)
        if sym:
            return sym
        return f"{sec.name}+{a - sec.addr:#x}"

    def function(self, name):
        if name not in self.funcs:
            raise KeyError(f"{name}: not in the original's symbol table")
        start, size = self.funcs[name]
        code = self.m.read(start, size)
        items = _decode(code, start, _layout(start, start + size, self.m.code_marks))
        regs = {}
        for it in items:
            if it.mnemonic == ".word":
                continue
            m = PCLDR.match(it.op_str)
            if it.mnemonic.startswith("ldr") and not it.mnemonic.startswith("ldrd") and m:
                lit = ((it.addr + 4) & ~3) + int(m.group(2), 0)
                v = self.m.u32(lit)
                regs[m.group(1)] = v
                it.note = f"lit {v:#x}"
                continue
            m = ADDPC.match(it.op_str)
            if it.mnemonic == "add" and m and m.group(1) in regs:
                t = (regs.pop(m.group(1)) + it.addr + 4) & 0xFFFFFFFF
                it.note = f"-> {self.describe(t) or hex(t)}"
                continue
            m = VLDR.match(it.op_str)
            if it.mnemonic.startswith("vldr") and m:
                lit = ((it.addr + 4) & ~3) + int(m.group(2), 0)
                if m.group(1).startswith("s"):
                    it.note = f"= {struct.unpack('<f', self.m.read(lit, 4))[0]!r}"
                else:
                    it.note = f"= {struct.unpack('<d', self.m.read(lit, 8))[0]!r}"
                continue
            m = ADR.match(it.op_str)
            if m and (it.mnemonic == "adr" or (it.mnemonic == "addw" and ", pc," in it.op_str)):
                a = ((it.addr + 4) & ~3) + int(m.group(2), 0)
                b = self.m.read(a, 64)
                s = _printable(b)
                it.note = f"=> {s!r}" if s else f"=> [{', '.join(repr(f) for f in struct.unpack('<2f', b[:8]))}]"
                continue
            if it.target is not None and not (start <= it.target < start + size):
                t = it.target
                it.note = self.plt.get(t) or self.plt.get(t & ~3) or self.symat(t) or self.symat(t | 1) or ""
        return start, size, items


def _obj_symbols(elf):
    for s in elf.iter_sections():
        if isinstance(s, SymbolTableSection):
            return s
    return None


class Object:
    """One of our relocatable objects (compiled with tools/cc.sh)."""

    def __init__(self, path):
        self.f = open(path, "rb")
        self.elf = ELFFile(self.f)
        self.symtab = _obj_symbols(self.elf)
        self.relocs = {}  # section index -> {offset: symbol description}
        for sec in self.elf.iter_sections():
            if isinstance(sec, RelocationSection):
                st = self.elf.get_section(sec["sh_link"])
                out = self.relocs.setdefault(sec["sh_info"], {})
                for r in sec.iter_relocations():
                    sym = st.get_symbol(r["r_info_sym"])
                    name = sym.name
                    if not name and sym["st_info"]["type"] == "STT_SECTION":
                        name = self.elf.get_section(sym["st_shndx"]).name
                    out[r["r_offset"]] = name

    def symbol(self, name):
        for sym in self.symtab.iter_symbols():
            if sym.name == name and sym["st_info"]["type"] == "STT_FUNC" and sym["st_size"] and \
                    isinstance(sym["st_shndx"], int):
                return sym
        raise KeyError(f"{name}: not in the object")

    def reader(self, name):
        """read(offset, size) over the section holding function `name` (offsets as in its items)."""
        data = self.elf.get_section(self.symbol(name)["st_shndx"]).data()
        return lambda a, n: data[a:a + n]

    def function(self, name):
        sym = self.symbol(name)
        shndx = sym["st_shndx"]
        data = self.elf.get_section(shndx).data()
        start, size = sym["st_value"] & ~1, sym["st_size"]
        marks = sorted((s["st_value"], s.name[1]) for s in self.symtab.iter_symbols()
                       if s["st_shndx"] == shndx and s.name[:2] in ("$t", "$a", "$d"))
        items = _decode(data[start:start + size], start, _layout(start, start + size, marks))
        rel = self.relocs.get(shndx, {})
        for it in items:
            for o in range(it.addr, it.addr + it.size):
                if o in rel:
                    it.note = rel[o]
                    it.target = None  # a relocated call or branch: its encoded target means nothing yet
                    break
            m = PCLDR.match(it.op_str)
            if not it.note and it.mnemonic.startswith("ldr") and m:  # the literal it loads names a symbol
                lit = ((it.addr + 4) & ~3) + int(m.group(2), 0)
                if lit in rel:
                    it.note = f"lit {rel[lit]}"
            m = VLDR.match(it.op_str)
            if not it.note and it.mnemonic.startswith("vldr") and m:
                lit = ((it.addr + 4) & ~3) + int(m.group(2), 0)
                fmt, n = ("<f", 4) if m.group(1).startswith("s") else ("<d", 8)
                if lit + n <= len(data):
                    it.note = f"= {struct.unpack(fmt, data[lit:lit + n])[0]!r}"
        return start, size, items


def line_map(path, start, size, symbol=None):
    """{address: 'file:line'} for the first instruction of each line run (tools/lines.py's reading of the DWARF)."""
    import lines
    text = lines.objdump(path, start, start + size) if symbol is None else lines.objdump(path, symbol=symbol)
    out = {}
    for loc, ins in lines.runs(text):
        out.setdefault(int(ins[0][0], 16), loc)
    return out
