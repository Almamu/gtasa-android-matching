#!/usr/bin/env python3
"""Search the order of a block of statements for the one that matches a function, by hill climbing.

    python tools/permuter.py lib/armeabi-v7a/libGTASA.so FILE.cpp MANGLED_NAME [-n 400] [--seed 1] [-I DIR]

FILE.cpp holds the function, with the statements whose order is free between `// PERMUTE BEGIN` and
`// PERMUTE END` lines, one statement per line. Each candidate order is compiled with tools/cc.sh and scored by
the instructions that differ from the original (tools/funcdiff.py, plus the size difference); orders that don't
compile (a use before its definition) are skipped. Prints the best order found, and stops at a match.

Why order matters with the same arithmetic: without fast-math, LLVM's Reassociate pass still orders the operands
of every commutative operation by rank, lowest first (ties keep the source order), and the rank of a load or a call
is its position in the function. So where a value is loaded or computed decides operand order, and with it
registers and scheduling. See docs/headers.md.
"""
import argparse
import os
import random
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def split(path):
    lines = open(path).read().split("\n")
    try:
        a = next(i for i, l in enumerate(lines) if l.strip() == "// PERMUTE BEGIN")
        b = next(i for i, l in enumerate(lines) if l.strip() == "// PERMUTE END")
    except StopIteration:
        sys.exit(f"{path}: no // PERMUTE BEGIN / // PERMUTE END block")
    return lines[:a], lines[a + 1:b], lines[b + 1:]


def score(binary, src, func, includes, tmp):
    cpp, obj = os.path.join(tmp, "p.cpp"), os.path.join(tmp, "p.o")
    with open(cpp, "w") as f:
        f.write(src)
    r = subprocess.run([os.path.join(HERE, "cc.sh"), cpp, obj] + [f"-I{i}" for i in includes],
                       capture_output=True, cwd=ROOT)
    if r.returncode:
        return None
    out = subprocess.run([sys.executable, "-B", os.path.join(HERE, "funcdiff.py"), binary, obj, "-v", "-f", func],
                         capture_output=True, text=True, cwd=ROOT).stdout
    if out.startswith("OK"):
        return 0
    m = re.search(r"ours (\d+) bytes, original (\d+) bytes", out)
    if not m:
        return None
    diff = sum(1 for l in out.splitlines() if l.startswith("  !") and " bl" not in l)
    return diff + abs(int(m.group(1)) - int(m.group(2)))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary")
    ap.add_argument("file")
    ap.add_argument("func")
    ap.add_argument("-n", type=int, default=400, help="candidates to try")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("-I", dest="includes", action="append", default=[os.path.join(ROOT, "src")])
    args = ap.parse_args()
    random.seed(args.seed)
    head, block, tail = split(args.file)
    build = lambda order: "\n".join(head + order + tail)
    with tempfile.TemporaryDirectory(prefix="permuter-") as tmp:
        best = list(block)
        best_score = score(args.binary, build(best), args.func, args.includes, tmp)
        if best_score is None:
            sys.exit("the file as given doesn't compile, or the function isn't in it")
        print(f"start: {best_score}")
        tried = {tuple(best)}
        for n in range(args.n):
            if best_score == 0:
                break
            cand = list(best)
            for _ in range(random.choice((1, 1, 1, 2, 3))):  # mostly single moves, sometimes a few
                i, j = random.sample(range(len(cand)), 2)
                if random.random() < 0.5:
                    cand[i], cand[j] = cand[j], cand[i]
                else:
                    cand.insert(j, cand.pop(i))
            if tuple(cand) in tried:
                continue
            tried.add(tuple(cand))
            s = score(args.binary, build(cand), args.func, args.includes, tmp)
            if s is not None and s <= best_score:
                if s < best_score:
                    print(f"{n}: {s}")
                best, best_score = cand, s
    print("MATCH" if best_score == 0 else f"best: {best_score} differing instructions")
    print("\n".join(best))
    return 0 if best_score == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
