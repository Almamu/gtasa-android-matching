#!/usr/bin/env python3
"""Align our copy of a function with the original's instruction by instruction, and show where they differ.

    python tools/idiff.py lib/armeabi-v7a/libGTASA.so our.o MANGLED... [-C 2] [--all] [-n]

tools/funcdiff.py reports the first differing byte, which says little once a large function has drifted by an
instruction or two. This aligns the two instruction streams (difflib) and prints only the regions that differ, with
`-C` lines of context, plus a similarity ratio. Branch targets and PC-relative offsets are ignored when aligning
(they shift with everything before them), as are literal pool words; the original's side is annotated like
tools/anno.py's (call targets, GOT slots, constants). `--all` prints the whole aligned listing; `-n` only the
summary line per function. A static initializer named after another file than the original's (a scratch copy
compiled as foo_v2.cpp) is compared with the original object's, as in tools/funcdiff.py.
"""
import argparse
import difflib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import armdis  # noqa: E402
import elfmodel  # noqa: E402

IMM = re.compile(r"#-?(0x[0-9a-f]+|\d+)")
CONDS = ("eq", "ne", "cs", "hs", "cc", "lo", "mi", "pl", "vs", "vc", "hi", "ls", "ge", "lt", "gt", "le")


def key(it):
    """What must be equal for two instructions to align: the operands, without PC-relative offsets."""
    if it.mnemonic in (".word", ".short"):
        return ".data"
    ops, mn = it.op_str, it.mnemonic
    if ops.startswith("#") and (mn.startswith("blx") or mn == "bl" or (len(mn) == 4 and mn[2:] in CONDS)):
        # a call in an object is BL until the linker makes it BLX (ARM PLT entries), conditional ones too
        return ("bl" + mn[3:] if mn.startswith("blx") else mn) + " #N"
    if it.is_branch() or "[pc" in ops or mn in ("adr", "tbb", "tbh") or ", pc," in ops:
        ops = IMM.sub("#N", ops)
        mn = mn[:-2] if mn.endswith(".w") else mn  # narrow/wide encodings follow the offset
        if mn == "addw" and ", pc," in ops:
            mn, ops = "adr", ops.replace(", pc,", ",")
    return f"{mn} {ops}"


def fmt(it, note=True):
    if it is None:
        return ""
    n = f"  {it.note}" if note and it.note and it.mnemonic != ".word" else ""
    return f"{it.offset:5x}: {it.text}{n}"


def compare(name, ours, orig, context, everything, quiet):
    a = [i for i in ours if i.mnemonic not in (".word", ".short")]
    b = [i for i in orig if i.mnemonic not in (".word", ".short")]
    sm = difflib.SequenceMatcher(None, [key(i) for i in a], [key(i) for i in b], autojunk=False)
    same = sum(n for _, _, n in sm.get_matching_blocks())
    head = (f"== {name}: ours {len(a)} instructions ({sum(i.size for i in ours)} bytes), original {len(b)} "
            f"({sum(i.size for i in orig)} bytes); {same} aligned, ratio {sm.ratio():.3f}")
    print(head)
    if quiet:
        return
    w = 64
    ops = sm.get_opcodes()
    for k, (tag, i1, i2, j1, j2) in enumerate(ops):
        if tag == "equal":
            if everything:
                for x, y in zip(a[i1:i2], b[j1:j2]):
                    print(f"    {fmt(x):{w}} {fmt(y)}")
                continue
            n = i2 - i1
            lead = min(context, n) if k > 0 else 0
            trail = min(context, n - lead) if k + 1 < len(ops) else 0
            for x, y in zip(a[i1:i1 + lead], b[j1:j1 + lead]):
                print(f"    {fmt(x):{w}} {fmt(y)}")
            if n > lead + trail:
                print(f"    ... {n - lead - trail} aligned")
            for x, y in zip(a[i2 - trail:i2], b[j2 - trail:j2]):
                print(f"    {fmt(x):{w}} {fmt(y)}")
            continue
        mark = {"replace": "!", "delete": "<", "insert": ">"}[tag]
        for m in range(max(i2 - i1, j2 - j1)):
            x = a[i1 + m] if i1 + m < i2 else None
            y = b[j1 + m] if j1 + m < j2 else None
            print(f"  {mark} {fmt(x):{w}} {fmt(y)}")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary")
    ap.add_argument("obj")
    ap.add_argument("names", nargs="+")
    ap.add_argument("-C", "--context", type=int, default=2, help="aligned lines around each difference")
    ap.add_argument("--all", action="store_true", help="the whole aligned listing")
    ap.add_argument("-n", action="store_true", help="only the summary line")
    args = ap.parse_args()
    orig, obj = armdis.Original(args.binary), armdis.Object(args.obj)
    status = 0
    for name in args.names:
        try:
            _, _, ours = obj.function(name)
            try:
                _, _, theirs = orig.function(name)
            except KeyError:
                if not name.startswith("_GLOBAL__sub_I_"):
                    raise
                names = [s.name for s in obj.symtab.iter_symbols() if s["st_info"]["type"] == "STT_FUNC"]
                sinit = elfmodel.load(args.binary).static_initializer(names)
                if sinit is None:
                    raise
                _, _, theirs = orig.function(sinit)
                name = f"{name} (as {sinit})"
        except KeyError as e:
            print(e.args[0])
            status = 1
            continue
        compare(name, ours, theirs, args.context, args.all, args.n)
    return status


if __name__ == "__main__":
    sys.exit(main())
