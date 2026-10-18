#!/usr/bin/env python3
"""Split the original libGTASA.so into one assembly file per original object, and relink them.

    split.py lib/armeabi-v7a/libGTASA.so [-o build/split] [--link] [--compare]

Each game object becomes build/split/src/NNN_<name>.s: its bytes in every section, the global symbols it defines,
and only the relocations the linker needs to rebuild what it generates (PLT entries, GOT slots, dynamic relocations,
unwind tables). Addends are chosen so the linker writes back the original bytes; everything else (direct branches,
PC-relative data references) is already final, because every piece lands at its original address. The NDK's own
objects (crtbegin_so, libandroid_support, libgcc, crtend_so) are linked from the NDK itself.

See docs/source-layout.md for why this reproduces the original, and the model in tools/elfmodel.py.
"""
import argparse
import bisect
import collections
import concurrent.futures
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import elfmodel  # noqa: E402

NDK = os.environ.get("ANDROID_NDK_HOME", "")
TC = f"{NDK}/toolchains/arm-linux-androideabi-4.9/prebuilt/linux-x86_64"
PLAT = f"{NDK}/platforms/android-24/arch-arm/usr/lib"
AS = f"{TC}/bin/arm-linux-androideabi-as"
LD = f"{TC}/bin/arm-linux-androideabi-ld.bfd"
SUPPORT = f"{NDK}/sources/cxx-stl/llvm-libc++/libs/armeabi-v7a/libandroid_support.a"
LIBGCC = f"{TC}/lib/gcc/arm-linux-androideabi/4.9.x/armv7-a/libgcc.a"
# The original link line after the objects, from where each library's name and its members' symbols sit in
# .dynstr (ld adds a library's name when it loads it): libandroid_support.a after -lSCAnd, libgcc.a between -llog
# and -lEGL. Then the NDK driver's own -lgcc -ldl -lc -lgcc -ldl and crtend_so.o.
LINK_LIBS = ["-lSCAnd", SUPPORT, "-landroid", "-lc", "-lm", "-llog", LIBGCC, "-lEGL", "-lGLESv2", "-lOpenSLES",
             "-lImmEmulatorJ", "-lOpenAL32", "-lstdc++", "-ldl"]
RELRO_ALIGN = 16
# The libOpenAL32.so the game was linked against wasn't the APK's: a common symbol that a shared library also
# defines takes the library's section alignment, and the original places DisabledEffects 8-aligned where the APK's
# library (.bss aligned 16) gives 16. So the link uses a copy whose .bss alignment is lowered.
PATCHED_LIBS = {"libOpenAL32.so": {".bss": 4}}
# DisabledEffects is also the only defined symbol with version index 0 in the original. ld.bfd (2.25 elflink.c) gives
# a common symbol that, and the library section's alignment, only when the library's definition is seen before the
# common: so the common came after libOpenAL32.so on the link line, in a common block of its own (the original
# places it last, 8-aligned, after a gap). Its object still references it, which records its name where it was.
LATE_COMMONS = {"DisabledEffects"}

# output section -> (input section name, assembler flags and type)
DATA_SECTIONS = {
    ".rodata": ('.rodata', '"a",%progbits'),
    ".ARM.extab": ('.ARM.extab', '"a",%progbits'),
    ".init_array": ('.init_array', '"aw",%init_array'),
    ".fini_array": ('.fini_array', '"aw",%fini_array'),
    ".data.rel.ro": ('.data.rel.ro', '"aw",%progbits'),
    ".data": ('.data', '"aw",%progbits'),
    ".bss": ('.bss', '"aw",%nobits'),
}


def align_of(addr, cap=64):
    a = 1
    while a < cap and addr % (a * 2) == 0:
        a *= 2
    return a


class Piece:
    """One original object: its ranges per input section, and what goes in them."""

    def __init__(self, order, unit):
        self.order = order
        self.unit = unit
        self.ranges = {}  # input section name -> (start, end)
        self.defs = []  # dynamic symbols defined here
        self.mentions = set()  # names this object mentions (for the symbol table order)
        self.relocs = collections.defaultdict(list)  # address -> [(type, target, addend bytes or None)]
        self.labels = {}  # address -> local label name
        self.comms = []  # (symbol, alignment) of common symbols

    def label(self, addr):
        if addr not in self.labels:
            self.labels[addr] = f".Lp{self.order}_{addr:x}"
        return self.labels[addr]


class Splitter:
    def __init__(self, m):
        self.m = m
        self.problems = []
        self.ndk = {int(u["order"]) for u in m.units if u["area"] == "ndk"}
        self.pieces = {int(u["order"]): Piece(int(u["order"]), u) for u in m.units
                       if int(u["order"]) not in self.ndk}
        text = m.sec[".text"]
        crt = m.units[0]
        self.main_start = int(crt["text_ranges"].split()[-1].split("-")[0], 16)
        for p in self.pieces.values():
            for r in p.unit["text_ranges"].split():
                a, b = (int(x, 16) for x in r.split("-"))
                p.ranges[".text.startup" if a < self.main_start else ".text"] = (a, b)
        self._ndk_bounds()
        self._commons()
        self._data_ranges()
        self._exidx()
        self._index_ranges()

    # -- where the NDK's objects sit ---------------------------------------------------------------------------------

    def _ndk_bounds(self):
        """Per section, the part before the game's objects (crtbegin_so) and after them (libandroid_support, libgcc,
        crtend_so), from the NDK objects' own mapping and local symbols."""
        m = self.m
        ndk_names = {u["object"] for u in m.units if u["area"] == "ndk" and u["object"]}
        head = {}
        tail = {}
        found = []
        for s in m.symtab:
            if not isinstance(s.shndx, int) or s.type in ("FILE", "SECTION"):
                continue
            # the unnamed last group holds linker mapping symbols for every section; only its functions and objects
            # (the NDK's, forced local by --exclude-libs) say where the NDK's part starts
            if s.obj not in ndk_names and not (s.obj == "" and s.type in ("FUNC", "OBJECT")):
                continue
            sec = next((x for x in m.sections if x.index == s.shndx), None)
            if sec is None or "A" not in sec.flags:
                continue
            if s.obj == "crtbegin_so.c":
                continue
            found.append((sec.name, s.addr))
        # crtbegin_so (first in the link): .data starts with its __dso_handle, .fini_array with its entry, .text with
        # its .text.exit; its forced-local symbols there aren't part of the NDK's tail
        head[".data"] = m.sec[".data"].addr + 4
        head[".fini_array"] = m.sec[".fini_array"].addr + 4
        game_start = {".text": self.main_start + 0x2c}
        for name, addr in found:
            if addr >= head.get(name, game_start.get(name, m.sec[name].addr + 1)):
                tail[name] = min(tail.get(name, m.sec[name].end), addr)
        tail[".fini_array"] = m.sec[".fini_array"].end - 4  # crtend_so
        tail[".init_array"] = m.sec[".init_array"].end - 4  # crtend_so
        self.head, self.tail = head, tail

    def _commons(self):
        """C tentative definitions (common symbols) end .bss. ld.bfd gives each object a COMMON section, placed in
        link order after all .bss, holding that object's commons in symbol hash table order (.dynsym order). A
        common's alignment is the smallest that puts it where it is, given where the one before it ends."""
        m = self.m
        addrs, objs = m.anchors[".bss"]
        start, most = None, -1
        for a, o in zip(addrs, objs):
            if o < most:
                start = a
                break
            most = max(most, o)
        self.commons = []
        if start is None:
            return
        index = {s.name: i for i, s in enumerate(m.dynsym)}
        syms = sorted((s for s in m.dynsym if isinstance(s.shndx, int) and s.type == "OBJECT"
                       and start <= s.value < m.sec[".bss"].end), key=lambda s: s.value)
        pos = start
        for s in syms:
            align = 1
            while (pos + align - 1) // align * align != s.value:
                align *= 2
                if align > 1 << 12:
                    self.problems.append(f"common {s.name} at {s.value:#x} can't follow {pos:#x}")
                    break
            self.commons.append((s, align))
            pos = s.value + s.size
        self.tail[".bss"] = start

    def _index_ranges(self):
        # The output section's start must come out where the original's is. ld aligns it to its inputs' largest
        # alignment, so the first game piece in each output section gets the smallest alignment that takes the end
        # of the section before to this one's start.
        alloc = sorted((s for s in self.m.sections if "A" in s.flags), key=lambda s: s.addr)
        need = {}
        for prev, sec in zip(alloc, alloc[1:]):
            a = 1
            while (prev.end + a - 1) // a * a != sec.addr and a < 1 << 12:
                a *= 2
            need[sec.name] = a
        # The read-write segment's start isn't reached by aligning the section before (it's in another segment):
        # ld puts it where RELRO ends on a page boundary, then rounds it down to the relro sections' largest
        # alignment, which in the original was 16 (0x6604ac -> 0x6604a0). The first section there carries it.
        rw = min((s for s in alloc if "W" in s.flags), key=lambda s: s.addr)
        need[rw.name] = RELRO_ALIGN
        self.section_align = {}  # piece range start -> alignment
        for name, a in need.items():
            starts = [p.ranges[k][0] for p in self.pieces.values() for k in p.ranges
                      if (k.startswith(".text") if name == ".text" else k == DATA_SECTIONS.get(name, (None,))[0])
                      and p.ranges[k][1] > p.ranges[k][0]]
            if a > 1 and starts:
                first = min(starts)
                if first != self.m.sec[name].addr and name not in (".text",):
                    continue  # an NDK object (crtbegin_so) comes first and carries it
                if first % a:
                    self.problems.append(f"{name}: first piece at {first:#x} can't carry alignment {a}")
                else:
                    self.section_align[first] = a
        self.intervals = sorted((a, b, p.order) for p in self.pieces.values() for a, b in p.ranges.values() if b > a)
        self.interval_starts = [a for a, _, _ in self.intervals]

    # -- data ranges -------------------------------------------------------------------------------------------------

    def _data_ranges(self):
        """Each object's range in each data section, from the ownership anchors. Objects are laid out in link order,
        so owners must not go backwards; where they would, the address goes to the earlier object."""
        m = self.m
        for name in DATA_SECTIONS:
            sec = m.sec.get(name)
            if sec is None:
                continue
            start = self.head.get(name, sec.addr)
            end = self.tail.get(name, sec.end)
            points = []
            if name in (".init_array", ".fini_array"):
                for a in range(start, end, 4):
                    points.append((a, m.owner(m.u32(a) & ~1)))
            elif name == ".ARM.extab":
                points = sorted(self.extab_owner.items()) if hasattr(self, "extab_owner") else []
            elif name in m.anchors:
                addrs, objs = m.anchors[name]
                points = [(a, o) for a, o in zip(addrs, objs) if start <= a < end]
            points = [(a, o) for a, o in points if o is not None and o in self.pieces]
            if not points:
                continue
            fixed = []
            for a, o in points:
                if fixed and o < fixed[-1][1]:
                    self.problems.append(f"{name} {a:#x}: owner {o} after {fixed[-1][1]}, kept with the earlier one")
                    continue
                if fixed and o == fixed[-1][1]:
                    continue
                fixed.append((a, o))
            fixed[0] = (start, fixed[0][1])
            for (a, o), nxt in zip(fixed, fixed[1:] + [(end, None)]):
                self.pieces[o].ranges[DATA_SECTIONS[name][0]] = (a, nxt[0])

    # -- unwind tables -----------------------------------------------------------------------------------------------

    def _exidx(self):
        """Per object, its .ARM.exidx entries (owner = the function's object), and the .ARM.extab entries they use."""
        m = self.m
        sec = m.sec[".ARM.exidx"]
        end = self.tail.get(".ARM.exidx", sec.end)
        self.exidx = collections.defaultdict(list)  # order -> [(entry address, function, word1)]
        self.extab_owner = {}
        for a in range(sec.addr, end, 8):
            w0, w1 = m.u32(a), m.u32(a + 4)
            fn = (a + ((w0 & 0x7FFFFFFF) ^ 0x40000000) - 0x40000000) & 0xFFFFFFFF
            o = m.owner(fn)
            if o not in self.pieces:
                if o not in self.ndk:  # the NDK's own entries (crtbegin_so's EXIDX_CANTUNWIND) come from the NDK
                    self.problems.append(f".ARM.exidx {a:#x}: function {fn:#x} isn't in a game object")
                continue
            self.exidx[o].append((a, fn, w1))
            if w1 != 1 and not w1 & 0x80000000:
                tab = (a + 4 + ((w1 & 0x7FFFFFFF) ^ 0x40000000) - 0x40000000) & 0xFFFFFFFF
                self.extab_owner.setdefault(tab, o)
        everything = sorted((fn, w1) for lst in self.exidx.values() for _, fn, w1 in lst)
        self.exidx_fns = [fn for fn, _ in everything]
        self.exidx_words = [w1 for _, w1 in everything]
        # extab ranges now that owners are known
        self._data_ranges_for(".ARM.extab")

    def _data_ranges_for(self, name):
        saved = {k: v for k, v in DATA_SECTIONS.items()}
        for k in list(DATA_SECTIONS):
            if k != name:
                del DATA_SECTIONS[k]
        try:
            self._data_ranges()
        finally:
            DATA_SECTIONS.clear()
            DATA_SECTIONS.update(saved)

    # -- symbols and relocations -------------------------------------------------------------------------------------

    def owner(self, addr):
        """The game object whose piece holds addr (by the pieces' ranges), or None."""
        i = bisect.bisect_right(self.interval_starts, addr) - 1
        if i >= 0 and self.intervals[i][0] <= addr < self.intervals[i][1]:
            return self.intervals[i][2]
        for s, align in self.commons:
            if s.value <= addr < s.value + max(s.size, 1):
                return self.m.owner(s.value)
        return None

    def collect(self):
        m = self.m
        common = {s.name for s, _ in self.commons}
        self.late_commons = []
        for s, align in self.commons:
            o = self.m.owner(s.value)
            if o in self.pieces:
                if s.name in LATE_COMMONS:
                    self.late_commons.append((s, align))
                else:
                    self.pieces[o].comms.append((s, align))
                self.pieces[o].mentions.add(s.name)
        for s in m.dynsym:
            if isinstance(s.shndx, int) and s.bind in ("GLOBAL", "WEAK") and s.shndx != 0 and s.name not in common:
                o = self.owner(s.addr)
                if o is not None:
                    self.pieces[o].defs.append(s)
                    self.pieces[o].mentions.add(s.name)
        plt = m.plt_symbols()
        # functions the linker forced local (--exclude-libs) still have their global names in the objects
        local_names = {s.addr: s.name for s in m.symtab if s.obj == "" and isinstance(s.shndx, int)
                       and s.type in ("FUNC", "OBJECT")}
        exported = {}
        for s in m.dynsym:
            if isinstance(s.shndx, int) and s.type == "FUNC":
                exported.setdefault(s.addr, s.name)
        for a, t, kind in m.calls():
            o = self.owner(a)
            if o is None:
                continue
            p = self.pieces[o]
            if t in plt and plt[t]:
                rel = "R_ARM_THM_JUMP24" if kind == "b.w" else "R_ARM_THM_CALL"
                p.relocs[a].append((rel, plt[t], None))
                p.mentions.add(plt[t])
            elif t in exported:
                p.mentions.add(exported[t])
            elif t in local_names:
                p.mentions.add(local_names[t])
        slots = elfmodel._got_slots(m)
        for lit, slot, v, q in elfmodel.got_refs(m):
            o = self.owner(lit)
            if o is None:
                continue
            typ, name = slots[slot]
            if name is None:
                name = local_names.get(m.u32(slot) & ~1) or local_names.get(m.u32(slot))
            if name is None:
                self.problems.append(f"GOT slot {slot:#x} (used at {lit:#x}) has no symbol")
                continue
            addend = (v - (slot - lit)) & 0xFFFFFFFF  # GOT_PREL = GOT(S) + A - P
            self.pieces[o].relocs[lit].append(("R_ARM_GOT_PREL", name, addend))
            self.pieces[o].mentions.add(name)
        got = m.sec[".got"]
        for off, typ, name, _ in m.relocs[".rel.dyn"]:
            if got.addr <= off < got.end:
                continue
            o = self.owner(off)
            if o is None:
                name = m.section_of(off).name
                if not (self.tail.get(name, 1 << 32) <= off or off < self.head.get(name, 0)):
                    self.problems.append(f"dynamic relocation at {off:#x} isn't in a game object")
                continue
            p = self.pieces[o]
            if typ == "R_ARM_RELATIVE":
                p.relocs[off].append(("R_ARM_ABS32", None, m.u32(off)))  # against the piece itself, see emit
            elif typ == "R_ARM_ABS32":
                p.relocs[off].append(("R_ARM_ABS32", name, m.u32(off)))
                p.mentions.add(name)
            else:
                self.problems.append(f"unexpected {typ} at {off:#x}")

    # -- emitting ----------------------------------------------------------------------------------------------------

    def emit(self, p):
        m = self.m
        out = [f"@ {p.unit['object']} ({p.unit['source']})", ".syntax unified", ".thumb"]
        defs = {s.name: s for s in p.defs}
        for a, fn, w1 in self.exidx.get(p.order, ()):  # personality routines, referenced by the unwind entries
            word = w1 if w1 & 0x80000000 else m.u32((a + 4 + ((w1 & 0x7FFFFFFF) ^ 0x40000000) - 0x40000000)
                                                    & 0xFFFFFFFF) if w1 != 1 else 0
            if word & 0x80000000:
                p.mentions.add(f"__aeabi_unwind_cpp_pr{(word >> 24) & 0xF}")
        for name in sorted(p.mentions):  # LLVM writes global symbols sorted by name; the linker reads them in order
            s = defs.get(name)
            out.append(f".weak {name}" if s is not None and s.bind == "WEAK" else f".globl {name}")
        at = collections.defaultdict(list)
        for s in p.defs:
            at[s.addr].append(s)
        exidx_by_fn = {}
        for a, fn, w1 in list(self.exidx.get(p.order, ())) + [e for k in (".text.startup", ".text")
                                                         for e in self.exidx_entries(p, k) if e[0] is None]:
            exidx_by_fn.setdefault(fn, []).append((a, fn, w1))
            p.label(fn)
            if a is None:
                continue
            if w1 != 1 and not w1 & 0x80000000:
                p.label((a + 4 + ((w1 & 0x7FFFFFFF) ^ 0x40000000) - 0x40000000) & 0xFFFFFFFF)
        order = [".text.startup", ".text", ".rodata", ".ARM.extab", ".init_array", ".fini_array", ".data.rel.ro",
                 ".data", ".bss"]
        base_label = None
        content_name = {}  # section -> the input section its bytes went into
        for sec in order:
            if sec not in p.ranges:
                continue
            start, end = p.ranges[sec]
            if end <= start:
                continue
            flags = '"ax",%progbits' if sec.startswith(".text") else \
                DATA_SECTIONS[[k for k, v in DATA_SECTIONS.items() if v[0] == sec][0]][1]
            if start in self.section_align:
                # Pieces follow each other without gaps, so only a section's first one needs aligning, to put the
                # output section where the original's starts. The assembler pads a section's end to its alignment,
                # so the alignment goes on an empty section of its own just before (".rodata.align" still lands in
                # .rodata).
                out.append(f".section {sec}.align,{flags}")
                out.append(f".balign {self.section_align[start]}")
                # GAS creates .text, .data and .bss up front, so content there would come before .align: use a new
                # section after it (".bss.p" still goes into .bss)
                out.append(f".section {sec}.p,{flags}")
                content_name[sec] = f"{sec}.p"
            else:
                out.append(f".section {sec},{flags}")
            here = f".Lbase{p.order}_{sec.replace('.', '_')}"
            out.append(f"{here}:")
            if base_label is None:
                base_label = (here, start)
            out += self._bytes(p, sec, start, end, at, base_label)
        # unwind index entries, one section per text section
        for sec in (".text.startup", ".text"):
            if sec not in p.ranges:
                continue
            # named after the text section it indexes, so link_exidx can point it there
            name = ".ARM.exidx" + content_name.get(sec, sec)
            lo, hi = p.ranges[sec]
            entries = self.exidx_entries(p, sec)
            if not entries:
                continue
            out.append(f'.section {name},"a",%exidx')  # the ARM backend links it to {sec} by name
            for a, fn, w1 in entries:
                out.append(f".reloc ., R_ARM_PREL31, {p.labels[fn]}")
                out.append(".word 0")
                if w1 == 1 or w1 & 0x80000000:
                    pr = (w1 >> 24) & 0xF if w1 & 0x80000000 else None
                    if pr is not None:
                        out.append(f".reloc ., R_ARM_NONE, __aeabi_unwind_cpp_pr{pr}")
                    out.append(f".word {w1:#x}")
                else:
                    tab = (a + 4 + ((w1 & 0x7FFFFFFF) ^ 0x40000000) - 0x40000000) & 0xFFFFFFFF
                    first = m.u32(tab)
                    if first & 0x80000000:
                        out.append(f".reloc ., R_ARM_NONE, __aeabi_unwind_cpp_pr{(first >> 24) & 0xF}")
                    out.append(f".reloc ., R_ARM_PREL31, {p.labels[tab]}")
                    out.append(".word 0")
        for s, align in p.comms:
            out.append(f".comm {s.name}, {s.size}, {align}")
        return "\n".join(out) + "\n", base_label

    def exidx_entries(self, p, sec):
        """The unwind index entries for one of a piece's text sections: (entry address or None, function, word 1)."""
        if sec not in p.ranges:
            return []
        lo, hi = p.ranges[sec]
        entries = [e for e in self.exidx.get(p.order, ()) if lo <= e[1] < hi]
        if entries or hi <= lo:
            return entries
        # ld adds an EXIDX_CANTUNWIND for a text section without unwind entries, unless the entry before is one. In
        # the original, this object's entries matched the one before and ld merged them away; a copy of that entry
        # gets merged away again.
        i = bisect.bisect_left(self.exidx_fns, lo) - 1
        if i < 0 or self.exidx_words[i] == 1:
            return []
        if not self.exidx_words[i] & 0x80000000:
            self.problems.append(f"{piece_name(p)} {sec}: no unwind entries, after an out-of-line one")
            return []
        return [(None, lo, self.exidx_words[i])]

    def _bytes(self, p, sec, start, end, at, base_label):
        m = self.m
        out = []
        if sec == ".bss":
            cuts = sorted(a for a in set(at) | set(p.labels) if start <= a < end)
            pos = start
            for c in cuts:
                if c > pos:
                    out.append(f".space {c - pos}")
                    pos = c
                out += self._symbols_at(p, c, at, code=False)
            if end > pos:
                out.append(f".space {end - pos}")
            return out
        code = sec.startswith(".text")
        data = bytearray(m.read(start, end - start))
        relocs = {a: r for a, r in p.relocs.items() if start <= a < end}
        for a, rs in relocs.items():
            for typ, target, addend in rs:
                o = a - start
                if typ == "R_ARM_THM_CALL":
                    data[o:o + 4] = bytes.fromhex("fff7feff")  # bl .-4+4: addend -4
                elif typ == "R_ARM_THM_JUMP24":
                    data[o:o + 4] = bytes.fromhex("fff7febf")  # b.w with addend -4
                elif typ == "R_ARM_GOT_PREL":
                    data[o:o + 4] = addend.to_bytes(4, "little")
                elif typ == "R_ARM_ABS32" and target is None:
                    data[o:o + 4] = ((addend - base_label[1]) & 0xFFFFFFFF).to_bytes(4, "little")
                elif typ == "R_ARM_ABS32":
                    data[o:o + 4] = addend.to_bytes(4, "little")
        cuts = sorted(set(a for a in set(at) | set(p.labels) | set(relocs) if start <= a < end))
        pos = start
        for c in cuts + [end]:
            if c > pos:
                chunk = data[pos - start:c - start]
                for i in range(0, len(chunk), 16):
                    out.append(".byte " + ",".join(str(b) for b in chunk[i:i + 16]))
                pos = c
            if c == end:
                break
            out += self._symbols_at(p, c, at, code)
            for typ, target, addend in relocs.get(c, ()):
                sym = target if target is not None else base_label[0]
                out.append(f".reloc ., {typ}, {sym}")
        return out

    def _symbols_at(self, p, a, at, code):
        out = []
        if a in p.labels:
            out.append(f"{p.labels[a]}:")
        for s in at.get(a, ()):
            if s.type == "FUNC":
                out.append(f".type {s.name}, %function")
                if s.value & 1:
                    out.append(".thumb_func")
            elif s.type == "OBJECT":
                out.append(f".type {s.name}, %object")
            out.append(f".size {s.name}, {s.size}")
            out.append(f"{s.name}:")
        return out


def compare(original, relinked):
    """Compare the loadable images: program headers, then every allocated section's address, size and bytes.
    Returns the number of differing sections."""
    a, b = elfmodel.Model.__new__(elfmodel.Model), elfmodel.Model.__new__(elfmodel.Model)
    out = 0
    phdr = [elfmodel.run("readelf", "-l", "-W", f).split("Program Headers:")[1].split("Section to Segment")[0]
            for f in (original, relinked)]
    if phdr[0] != phdr[1]:
        print("program headers differ:")
        print(phdr[0])
        print(phdr[1])
        out += 1
    secs = []
    for f in (original, relinked):
        with open(f, "rb") as fh:
            data = fh.read()
        lst = {}
        for line in elfmodel.run("readelf", "-S", "-W", f).splitlines():
            mm = re.match(r"\s*\[\s*(\d+)\]\s+(\S+)\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+\S+\s+(\S*)", line)
            if mm and "A" in mm.group(7):
                lst[mm.group(2)] = (int(mm.group(4), 16), int(mm.group(5), 16), int(mm.group(6), 16), mm.group(3))
        secs.append((lst, data))
    (sa, da), (sb, db) = secs
    total = same = 0
    for name, (addr, off, size, typ) in sa.items():
        if name not in sb:
            print(f"{name}: missing")
            out += 1
            continue
        addr2, off2, size2, typ2 = sb[name]
        x = da[off:off + size] if typ != "NOBITS" else b""
        y = db[off2:off2 + size2] if typ2 != "NOBITS" else b""
        total += size
        if (addr, size, off) != (addr2, size2, off2) or x != y:
            out += 1
            diff = next((i for i in range(min(len(x), len(y))) if x[i] != y[i]), min(len(x), len(y)))
            nd = sum(1 for i in range(min(len(x), len(y))) if x[i] != y[i])
            print(f"{name}: original {addr:#x}+{size:#x} @{off:#x}, relinked {addr2:#x}+{size2:#x} @{off2:#x}; "
                  f"first byte difference at {addr + diff:#x}, {nd} bytes differ")
        else:
            same += size
    for name in sb:
        if name not in sa:
            print(f"{name}: extra")
            out += 1
    print(f"{len(sa) - out if out <= len(sa) else 0}/{len(sa)} allocated sections identical "
          f"({same}/{total} bytes in identical sections)")
    # The loadable image: the file bytes every PT_LOAD maps. The first segment starts at offset 0, so it includes
    # the ELF header, whose e_shoff (0x20) points past the non-loadable sections (DWARF, .symtab): outside the goal.
    import struct

    def loads(d):
        phoff, = struct.unpack_from("<I", d, 0x1C)
        phentsize, phnum = struct.unpack_from("<HH", d, 0x2A)
        segs = [struct.unpack_from("<8I", d, phoff + i * phentsize) for i in range(phnum)]
        return [(off, fsz) for t, off, _, _, fsz, _, _, _ in segs if t == 1]

    image = True
    for (o1, n1), (o2, n2) in zip(loads(da), loads(db)):
        x, y = bytearray(da[o1:o1 + n1]), bytearray(db[o2:o2 + n2])
        if o1 == 0 and o2 == 0:
            x[0x20:0x24] = y[0x20:0x24] = b"\0\0\0\0"
        if (o1, n1) != (o2, n2) or x != y:
            image = False
    print("loadable image identical (except e_shoff)" if image and len(loads(da)) == len(loads(db))
          else "loadable image differs")
    return out if not image else 0


def patch_section_align(src, dst, aligns):
    """Copy an ELF32 file, changing the sh_addralign of the named sections."""
    import struct
    with open(src, "rb") as f:
        data = bytearray(f.read())
    shoff, = struct.unpack_from("<I", data, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", data, 0x2E)
    hdrs = [list(struct.unpack_from("<10I", data, shoff + i * shentsize)) for i in range(shnum)]
    for i, h in enumerate(hdrs):
        o = hdrs[shstrndx][4] + h[0]
        name = data[o:data.index(0, o)].decode()
        if name in aligns:
            h[8] = aligns[name]
            struct.pack_into("<10I", data, shoff + i * shentsize, *h)
    with open(dst, "wb") as f:
        f.write(data)


def link_exidx(path):
    """GAS 2.25 links every .ARM.exidx* section to .text; point .ARM.exidx.X at X, as the linker sorts unwind entries
    by their text section's address. Patches the ELF32 section headers in place."""
    import struct
    with open(path, "r+b") as f:
        data = bytearray(f.read())
        shoff, = struct.unpack_from("<I", data, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", data, 0x2E)
        hdrs = [list(struct.unpack_from("<10I", data, shoff + i * shentsize)) for i in range(shnum)]
        strtab = hdrs[shstrndx]
        names = []
        for h in hdrs:
            o = strtab[4] + h[0]
            names.append(data[o:data.index(0, o)].decode())
        index = {n: i for i, n in enumerate(names)}
        changed = False
        for i, (n, h) in enumerate(zip(names, hdrs)):
            if n.startswith(".ARM.exidx.") and n[len(".ARM.exidx"):] in index:
                target = index[n[len(".ARM.exidx"):]]
                if h[6] != target:
                    h[6] = target
                    struct.pack_into("<10I", data, shoff + i * shentsize, *h)
                    changed = True
        if changed:
            f.seek(0)
            f.write(data)


def piece_name(p):
    return f"{p.order:03d}_{re.sub(r'[^A-Za-z0-9_]+', '_', os.path.splitext(os.path.basename(p.unit['object']))[0])}"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary")
    ap.add_argument("-o", "--out", default="build/split")
    ap.add_argument("--link", action="store_true", help="assemble the pieces and link them")
    ap.add_argument("--compare", action="store_true", help="compare the relinked library with the original")
    ap.add_argument("--ld-option", action="append", default=[], help="extra linker option (for experiments)")
    ap.add_argument("--no-split", action="store_true", help="relink the existing objects without regenerating")
    ap.add_argument("-j", "--jobs", type=int, default=os.cpu_count())
    args = ap.parse_args()

    src = os.path.join(args.out, "src")
    if args.no_split:
        files = sorted(os.path.join(src, f) for f in os.listdir(src) if f.endswith(".s"))
    else:
        m = elfmodel.load(args.binary)
        sp = Splitter(m)
        sp.collect()
        os.makedirs(src, exist_ok=True)
        for old in os.listdir(src):  # piece names follow the link order, which can change
            if old.endswith(".s"):
                os.remove(os.path.join(src, old))
        files = []
        for o in sorted(sp.pieces):
            p = sp.pieces[o]
            text, _ = sp.emit(p)
            path = os.path.join(src, piece_name(p) + ".s")
            with open(path, "w") as f:
                f.write(text)
            files.append(path)
        late = os.path.join(src, "late_commons.s.late")  # not a piece: linked after the libraries
        with open(late, "w") as f:
            f.write("@ common symbols that came after the shared libraries on the original link line\n")
            for s, align in sp.late_commons:
                f.write(f".comm {s.name}, {s.size}, {align}\n")
        print(f"wrote {len(files)} pieces to {src}")
        for prob in sp.problems[:30]:
            print("  " + prob)
        if len(sp.problems) > 30:
            print(f"  ... {len(sp.problems) - 30} more problems")
    if not args.link:
        return

    objdir = os.path.join(args.out, "obj")
    os.makedirs(objdir, exist_ok=True)

    def assemble(path):
        obj = os.path.join(objdir, os.path.basename(path)[:-2] + ".o")
        r = subprocess.run([AS, "-march=armv7-a", "-mfloat-abi=softfp", "-o", obj, path], capture_output=True,
                           text=True)
        if r.returncode == 0:
            link_exidx(obj)
        return obj, r.returncode, r.stderr

    objs = []
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for obj, rc, err in pool.map(assemble, files):
            if rc:
                print(f"assembling {obj} failed:\n{err[:2000]}")
                return 1
            objs.append(obj)
    late_obj = os.path.join(objdir, "late_commons.o")
    r = subprocess.run([AS, "-o", late_obj, "-"], input=open(os.path.join(src, "late_commons.s.late")).read(),
                       capture_output=True, text=True)
    if r.returncode:
        print(r.stderr)
        return 1
    libdir = os.path.join(args.out, "libs")
    os.makedirs(libdir, exist_ok=True)
    for name, aligns in PATCHED_LIBS.items():
        patch_section_align(os.path.join(os.path.dirname(args.binary), name), os.path.join(libdir, name), aligns)
    out = os.path.join(args.out, "libGTASA.so")
    cmd = [LD, *args.ld_option, f"--sysroot={NDK}/platforms/android-24/arch-arm", "-X", "-m", "armelf_linux_eabi",
           "-shared",
           "--hash-style=sysv", "-z", "now", "-z", "relro", "-z", "noexecstack", "-soname", "libGTASA.so",
           "--exclude-libs", "libandroid_support.a", "-Map", out + ".map", "-o", out, f"{PLAT}/crtbegin_so.o", *objs,
           f"-L{libdir}", f"-L{os.path.dirname(args.binary)}", f"-L{PLAT}", *LINK_LIBS, late_obj,
           LIBGCC, "-ldl", "-lc", LIBGCC, "-ldl", f"{PLAT}/crtend_so.o"]
    import shlex
    with open(os.path.join(args.out, "link.sh"), "w") as f:  # to rerun or vary the link by hand
        f.write("#!/bin/sh\n" + " ".join(shlex.quote(c) for c in cmd) + "\n")
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        print("link failed:\n" + r.stderr[:4000])
        return 1
    if r.stderr:
        print(r.stderr[:2000])
    print(f"linked {out}")
    if args.compare:
        return 1 if compare(args.binary, out) else 0


if __name__ == "__main__":
    sys.exit(main())
