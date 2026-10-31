#!/usr/bin/env python3
"""Compare the functions in a compiled object against the same functions in the original binary.

Bytes covered by relocations in the object (call targets, literal pool entries, ...) are masked, since they're only
filled in at link time. Everything else must be identical for a function to match.

    funcdiff.py lib/armeabi-v7a/libGTASA.so build/foo.o [build/bar.o ...] [-f name ...] [-v] [-q]
    funcdiff.py lib/armeabi-v7a/libGTASA.so --matching build/wip.txt > build/wip-matching.csv

The original's function table is cached in build/.cache, since parsing it takes a while.

A static initializer is named after its source file (`_GLOBAL__sub_I_Vehicle.cpp`), so a scratch copy of a unit
compiled under another name emits `_GLOBAL__sub_I_Vehicle_v2.cpp`. When an object's static initializer isn't in the
original, it's compared with the one of the original object that holds the object's other functions (printed as
`... as _GLOBAL__sub_I_Vehicle.cpp`). Sources named as the original's (the build, `--list`, `--matching`) never
need it.
"""
import argparse
import csv
import os
import pickle
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from capstone import CS_ARCH_ARM, CS_MODE_THUMB, Cs
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection

# ARM relocation types that only patch 2 bytes; everything else we see in code patches 4
NARROW_RELOCS = {102, 103}  # R_ARM_THM_JUMP11, R_ARM_THM_JUMP8
SINIT = "_GLOBAL__sub_I_"


def symbols(elf):
    for section in elf.iter_sections():
        if isinstance(section, SymbolTableSection):
            yield from section.iter_symbols()


def original_functions(elf):
    """name -> list of bytes for every sized function symbol in the linked binary."""
    sections = [s for s in elf.iter_sections() if s["sh_addr"] and s["sh_type"] == "SHT_PROGBITS"]
    funcs = {}
    seen = set()
    for sym in symbols(elf):
        if sym["st_info"]["type"] != "STT_FUNC" or sym["st_size"] == 0 or sym["st_shndx"] == "SHN_UNDEF":
            continue
        addr = sym["st_value"] & ~1
        if (sym.name, addr) in seen:
            continue
        seen.add((sym.name, addr))
        for s in sections:
            if s["sh_addr"] <= addr < s["sh_addr"] + s["sh_size"]:
                start = addr - s["sh_addr"]
                funcs.setdefault(sym.name, []).append(s.data()[start:start + sym["st_size"]])
                break
    return funcs


def load_original(path):
    st = os.stat(path)
    cache = os.path.join("build", ".cache", f"{os.path.basename(path)}-{st.st_size}-{int(st.st_mtime)}.pickle")
    try:
        with open(cache, "rb") as f:
            return pickle.load(f)
    except (OSError, pickle.PickleError, EOFError):
        pass
    with open(path, "rb") as f:
        funcs = original_functions(ELFFile(f))
    os.makedirs(os.path.dirname(cache), exist_ok=True)
    with open(cache, "wb") as f:
        pickle.dump(funcs, f)
    return funcs


def object_functions(elf):
    """name -> (bytes, mask) for every sized function symbol in a relocatable object."""
    relocs = {}
    for section in elf.iter_sections():
        if isinstance(section, RelocationSection):
            target = section["sh_info"]
            for r in section.iter_relocations():
                width = 2 if r["r_info_type"] in NARROW_RELOCS else 4
                relocs.setdefault(target, []).append((r["r_offset"], width))

    funcs = {}
    for sym in symbols(elf):
        if sym["st_info"]["type"] != "STT_FUNC" or sym["st_size"] == 0 or not isinstance(sym["st_shndx"], int):
            continue
        data = elf.get_section(sym["st_shndx"]).data()
        start = sym["st_value"] & ~1
        size = sym["st_size"]
        mask = bytearray(size)
        for offset, width in relocs.get(sym["st_shndx"], []):
            for i in range(offset, offset + width):
                if start <= i < start + size:
                    mask[i - start] = 1
        funcs[sym.name] = (data[start:start + size], mask)
    return funcs


def renamed_initializers(original, names, theirs):
    """{our name: the original's} for an object's static initializer named after another file than the original
    object's (a scratch copy compiled as foo_v2.cpp): the original's of the object holding the other functions in
    `names`. {} when there's none or no telling which."""
    lost = [n for n in names if n.startswith(SINIT) and n not in theirs]
    if not lost:
        return {}
    import elfmodel
    sinit = elfmodel.load(original).static_initializer([n for n in names if n in theirs])
    return {n: sinit for n in lost} if sinit else {}


def first_difference(ours, mask, theirs):
    for i in range(min(len(ours), len(theirs))):
        if not mask[i] and ours[i] != theirs[i]:
            return i
    return None if len(ours) == len(theirs) else min(len(ours), len(theirs))


def disassemble(code):
    cs = Cs(CS_ARCH_ARM, CS_MODE_THUMB)
    cs.skipdata = True  # literal pools: without it, capstone stops at the first one
    return [f"{i.address:5x}: {i.bytes.hex():<9} {i.mnemonic} {i.op_str}" for i in cs.disasm(bytes(code), 0)]


def show_diff(ours, theirs, width=60):
    a, b = disassemble(ours), disassemble(theirs)
    print(f"    {'ours':<{width}} original")
    for i in range(max(len(a), len(b))):
        left = a[i] if i < len(a) else ""
        right = b[i] if i < len(b) else ""
        marker = " " if left.split(" ", 2)[1:] == right.split(" ", 2)[1:] else "!"
        print(f"  {marker} {left:<{width}} {right}")


def compare_function(code, mask, candidates):
    """None if the code matches one of the original's functions of that name, else (best candidate, difference)."""
    diffs = [first_difference(code, mask, c) for c in candidates]
    if None in diffs:
        return None
    best = max(range(len(candidates)), key=lambda i: diffs[i])
    return candidates[best], diffs[best]


def per_object(theirs, paths):
    """One line per object: OK, or which of its functions differ. A line "path<TAB>names" lists functions the
    build takes from the original (config/nonmatching.csv): they're reported, not counted as matching."""
    bad = 0
    taken_total = 0
    for line in paths:
        path, _, taken = line.partition("\t")
        taken = taken.split()
        with open(path, "rb") as f:
            ours = object_functions(ELFFile(f))
        wrong = [n for n, (code, mask) in sorted(ours.items())
                 if n not in taken and (not theirs.get(n) or compare_function(code, mask, theirs[n]) is not None)]
        taken_total += len(taken)
        if taken:
            print(f"   {path}: {', '.join(taken)} taken from the original (config/nonmatching.csv)")
        if wrong:
            bad += 1
            print(f"XX {path}: {len(ours) - len(wrong)}/{len(ours)} functions match; differ: {' '.join(wrong[:8])}"
                  + (" ..." if len(wrong) > 8 else ""))
        else:
            print(f"OK {path}: {len(ours) - len(taken)} functions" + (f" (+{len(taken)} from the original)" if taken else ""))
    print(f"\n{len(paths) - bad}/{len(paths)} objects match" +
          (f"; {taken_total} functions taken from the original" if taken_total else ""))
    return 1 if bad else 0


def matching(theirs, lines):
    """For "path<TAB>object" lines (the compiled wip/ drafts, build/wip.txt), print the CSV of each object's functions
    that match the original's: the progress report counts them. An empty object is a draft that didn't compile."""
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(["object", "function"])
    for line in lines:
        path, _, obj = line.partition("\t")
        if not os.path.getsize(path):
            continue
        with open(path, "rb") as f:
            ours = object_functions(ELFFile(f))
        for n, (code, mask) in sorted(ours.items()):
            if theirs.get(n) and compare_function(code, mask, theirs[n]) is None:
                out.writerow([obj, n])
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("original", help="original linked binary (libGTASA.so)")
    parser.add_argument("objects", nargs="*", help="our compiled objects")
    parser.add_argument("--list", help="a file naming one object per line: report per object (used by make)")
    parser.add_argument("--matching", help="a file of compiled wip/ drafts (build/wip.txt): print their matching "
                        "functions as CSV (used by make report)")
    parser.add_argument("-f", "--function", action="append", help="only compare these functions (mangled names)")
    parser.add_argument("-v", "--verbose", action="store_true", help="show a disassembly diff for mismatches")
    parser.add_argument("-q", "--quiet", action="store_true", help="only print mismatches and the summary")
    args = parser.parse_args()

    theirs = load_original(args.original)
    if args.matching:
        return matching(theirs, [x for x in open(args.matching).read().splitlines() if x])
    if args.list:
        return per_object(theirs, [x for x in open(args.list).read().splitlines() if x] + args.objects)
    ours, renamed = {}, {}
    for path in args.objects:
        with open(path, "rb") as f:
            funcs = object_functions(ELFFile(f))
        ours.update(funcs)
        renamed.update(renamed_initializers(args.original, funcs, theirs))

    names = args.function or sorted(ours)
    matched = 0
    matched_bytes = total_bytes = 0
    for name in names:
        if name not in ours:
            print(f"?  {name}: not in object")
            continue
        code, mask = ours[name]
        total_bytes += len(code)
        candidates = theirs.get(renamed.get(name, name))
        alias = f" as {renamed[name]}" if name in renamed else ""
        if not candidates:
            print(f"?  {name}: not in original")
            continue
        diffs = [first_difference(code, mask, c) for c in candidates]
        if None in diffs:
            matched += 1
            matched_bytes += len(code)
            if not args.quiet:
                print(f"OK {name}{alias} ({len(code)} bytes)")
            continue
        best = max(range(len(candidates)), key=lambda i: diffs[i])
        print(f"XX {name}{alias}: ours {len(code)} bytes, original {len(candidates[best])} bytes, "
              f"first difference at +{diffs[best]:#x}")
        if args.verbose:
            show_diff(code, candidates[best])

    print(f"\n{matched}/{len(names)} functions match ({matched_bytes}/{total_bytes} bytes)")
    return 0 if matched == len(names) else 1


if __name__ == "__main__":
    sys.exit(main())
