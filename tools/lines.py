#!/usr/bin/env python3
"""Show an original function's instructions grouped by the source line they came from (the DWARF line table).

    python tools/lines.py lib/armeabi-v7a/libGTASA.so MANGLED... [--obj our.o] [-c]

Each run of instructions is printed under its `file:line` (lines from inlined headers keep their header's name), so
the source's statement order, the line a branch or a shared return belongs to, and how far apart the statements
were can be read off the original. `--obj` does the same for one of our objects (compiled with -g), to compare the
two line by line; `-c` prints only the line sequence (one line per run) instead of the instructions.
"""
import argparse
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import elfmodel  # noqa: E402


def objdump(path, start=None, stop=None, symbol=None):
    cmd = ["llvm-objdump", "-d", "-l", "--no-show-raw-insn"]
    if start is not None:
        cmd += [f"--start-address={start:#x}", f"--stop-address={stop:#x}"]
    if symbol:
        cmd += [f"--disassemble-symbols={symbol}"]
    return subprocess.run(cmd + [path], capture_output=True, text=True).stdout


def runs(text):
    """(location, [instructions]) in address order; location is 'file:line' with the path shortened."""
    out, loc = [], None
    for l in text.splitlines():
        m = re.match(r"^; (.+):(\d+)$", l)
        if m:
            name = m.group(1).replace("\\", "/")
            name = re.sub(r"^.*?/\.\./", "", name)
            loc = f"{name.split('Code/')[-1]}:{m.group(2)}"
            continue
        m = re.match(r"^\s+([0-9a-f]+):\s+(.*)$", l)
        if m and loc is not None:
            ins = re.sub(r"\s*@ imm = #-?0x[0-9a-f]+$", "", m.group(2)).strip()
            ins = re.sub(r"\t", " ", ins)
            if out and out[-1][0] == loc:
                out[-1][1].append((m.group(1), ins))
            else:
                out.append((loc, [(m.group(1), ins)]))
    return out


def show(title, rs, compact):
    print(f"== {title}")
    for loc, ins in rs:
        if compact:
            print(f"  {loc}  ({len(ins)})")
            continue
        print(f"; {loc}")
        for addr, i in ins:
            print(f"    {addr}: {i}")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary")
    ap.add_argument("names", nargs="+")
    ap.add_argument("--obj", help="also show this object's copy of each function")
    ap.add_argument("-c", action="store_true", help="only the sequence of lines")
    args = ap.parse_args()
    model = elfmodel.load(args.binary)
    funcs = {s.name: (s.value & ~1, s.size) for s in model.symtab if s.type == "FUNC"}
    for name in args.names:
        if name not in funcs:
            print(f"{name}: not in the symbol table")
            continue
        addr, size = funcs[name]
        show(f"{name} (original)", runs(objdump(args.binary, addr, addr + size)), args.c)
        if args.obj:
            show(f"{name} (ours)", runs(objdump(args.obj, symbol=name)), args.c)


if __name__ == "__main__":
    main()
