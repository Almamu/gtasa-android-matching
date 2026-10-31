#!/usr/bin/env python3
"""Compare the locals in our object's DWARF with the original's, function by function.

    python tools/dwcmp.py lib/armeabi-v7a/libGTASA.so our.o [-f MANGLED]... [-a] [-v]

Our objects are compiled with `-g`, so they carry the same kind of DWARF as the original: every function's locals
with their declaration lines and blocks. Where the two lists differ, the draft declares something the source
didn't (or the other way round), and that usually changes the code: a named temporary the original writes inline,
a dead local the draft gives a value, a local the draft lacks, or two declarations in another order. For each
function of `our.o` (or each `-f` name) this prints what differs:

- `missing:` locals the original has and ours doesn't (by name, every block of the function).
- `extra:` locals ours has and the original doesn't.
- `order:` the locals both have, in the original's order, when ours declares two of them the other way round (by
  declaration line, and for those on one line in one block by the DWARF's listing order, as `tools/locals.py`
  sorts them; locals on one line in different blocks, such as two expansions of one macro, aren't ordered).
- `inlined-missing:` locals of inlined callees (`callee.local`) the original has and ours doesn't: an inline body
  that declares a local ours doesn't, or a call ours doesn't inline. Only locals (`DW_TAG_variable`) are compared
  here: the callees' parameters follow from their signatures, and the same constructor or accessor
  (`CVector(x, y, z)`, `MagnitudeSqr`) shows up under another DIE in our objects.
- `fnscope-noloc:` function-scope variables the original lists before the parameters with no location (static
  locals, `docs/decompiling.md` §4.11) that ours lacks.

Names are compared, not types or lines (our lines aren't the original's). A local the draft named differently
shows up as one missing and one extra: renaming it changes no code, but the DWARF's name is the source's. Functions
that agree print nothing (`-a` prints them as `OK`); `-v` adds both lists of locals with their lines. Functions with
no DWARF in the original (or not in our object) print `no DWARF`.
"""
import argparse
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import elfmodel  # noqa: E402
from locals import VARS, Dwarf, first_line, parse  # noqa: E402


class Local:
    def __init__(self, scope, kind, name, line, rank, block):
        # scope: () for the function's own locals (blocks included), (callee,) for an inlined callee's;
        # block: the DIE that lists it (locals on one line are only ordered within one block)
        self.scope, self.kind, self.name, self.line, self.rank, self.block = scope, kind, name, line, rank, block


def collect(d, die):
    """The function's parameters and locals and those of its inlined calls, each once, following abstract
    origins (a concrete DIE only lists the variables that got a location)."""
    out, seen = [], set()

    def line(v):
        s = first_line(d.attr(v, "decl_line"))
        return int(s) if s.isdigit() else 0

    def walk(node, scope):
        if node is None:
            return
        rank = 0
        for c in node.children:
            if c.tag in VARS:
                o = c.ref("abstract_origin")
                key = o if o is not None else c.off
                if c.tag == "variable":
                    rank += 1
                if key in seen:
                    continue
                seen.add(key)
                parent = d.get(o).parent if o is not None and d.get(o) is not None else node
                out.append(Local(scope, c.tag, d.name(c), line(c), rank, parent.off))
            elif c.tag == "lexical_block":
                walk(c, scope)
                walk(d.origin(c), scope)
            elif c.tag == "inlined_subroutine":
                sub = scope + (d.name(c),)
                walk(c, sub)
                walk(d.origin(c), sub)

    walk(die, ())
    walk(d.origin(die), ())
    return out


def own_locals(vs):
    """The function's own locals (not parameters, not its inlined calls'), in declaration order."""
    return sorted((v for v in vs if not v.scope and v.kind == "variable"), key=lambda v: (v.line, v.rank))


def before(x, y):
    """Whether x is declared before y: by line, and on one line by the listing order within one block (locals
    from one macro expansion on one line in different blocks aren't ordered)."""
    if x.line != y.line:
        return x.line < y.line
    return x.block == y.block and x.rank < y.rank


def reordered(ours, orig):
    """Whether two locals both lists have (by unique name) are declared the other way round in ours."""
    names = [v.name for v in ours]
    o = {v.name: v for v in orig if [w.name for w in orig].count(v.name) == 1}
    u = {v.name: v for v in ours if names.count(v.name) == 1 and v.name in o}
    common = list(u)
    return any(before(u[x], u[y]) and before(o[y], o[x]) for x in common for y in common)


def inlined_locals(vs):
    return {(v.scope[-1], v.name) for v in vs if v.scope and v.kind == "variable"}


def fnscope_noloc(d, die):
    """Variables listed before the parameters with no location: function-scope statics."""
    names = []
    for node in (die, d.origin(die)):
        if node is None:
            continue
        for c in node.children:
            if c.tag == "formal_parameter":
                break
            if c.tag == "variable" and "location" not in c.attrs and "const_value" not in c.attrs:
                names.append(d.name(c))
    return names


def compare(orig, odie, ours, udie):
    a, b = collect(ours, udie), collect(orig, odie)
    ua, ub = [v.name for v in own_locals(a)], [v.name for v in own_locals(b)]
    notes = []
    missing = [n for n in ub if n not in ua]
    extra = [n for n in ua if n not in ub]
    if missing:
        notes.append("missing:" + ",".join(missing))
    if extra:
        notes.append("extra:" + ",".join(extra))
    if reordered(own_locals(a), own_locals(b)):
        notes.append("order:" + ",".join(n for n in ub if n in ua))
    im = sorted(inlined_locals(b) - inlined_locals(a))
    if im:
        notes.append("inlined-missing:" + ",".join(f"{f}.{v}" for f, v in im))
    statics = {v.name for v in a if not v.scope and v.kind == "variable"}
    st = [n for n in fnscope_noloc(orig, odie) if n not in statics]
    if st:
        notes.append("fnscope-noloc:" + ",".join(st))
    return notes, own_locals(a), own_locals(b)


def our_functions(path):
    """Our object's concrete subprograms by name (linkage name for C++), from a full dump (objects are small)."""
    d = Dwarf(path)
    parse(subprocess.run(["llvm-dwarfdump", "--debug-info", path], capture_output=True, text=True).stdout, d.dies)
    funcs = {}
    for die in list(d.dies.values()):
        if die.tag == "subprogram" and ("low_pc" in die.attrs or "ranges" in die.attrs):
            funcs.setdefault(d.name(die), die)
    return d, funcs


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary", help="the original libGTASA.so")
    ap.add_argument("obj", help="our object, compiled with -g (build/cc/...)")
    ap.add_argument("-f", dest="names", action="append", help="only this function (mangled; repeatable)")
    ap.add_argument("-a", "--all", action="store_true", help="also print the functions that agree")
    ap.add_argument("-v", "--verbose", action="store_true", help="print both lists of locals with their lines")
    args = ap.parse_args()
    m = elfmodel.load(args.binary)
    addr = {s.name: s.value & ~1 for s in m.symtab if s.type == "FUNC" and s.size}
    orig = Dwarf(args.binary)
    ours, funcs = our_functions(args.obj)
    for n in args.names or sorted(funcs):
        odie = orig.lookup(addr[n]) if n in addr else None
        if n not in funcs or odie is None:
            print(f"{n}\tno DWARF")
            continue
        notes, ua, ub = compare(orig, odie, ours, funcs[n])
        if not notes and not args.all:
            continue
        print(f"{n}\t" + ("\t".join(notes) if notes else "OK"))
        if args.verbose:
            print("    original: " + " ".join(f"{v.name}:{v.line}" for v in ub))
            print("    ours:     " + " ".join(f"{v.name}:{v.line}" for v in ua))


if __name__ == "__main__":
    sys.exit(main())
