#!/usr/bin/env python3
"""Compare the locals and inlined calls in our object's DWARF with the original's, function by function.

    python tools/dwcmp.py lib/armeabi-v7a/libGTASA.so our.o [-f MANGLED]... [-a] [-v] [--no-calls] [--frame]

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
- `calls-missing:`, `calls-extra:`, `calls-moved:` the inlined calls (`DW_TAG_inlined_subroutine`: callee and call
  line) the original has and ours doesn't, the other way round, and those both have at another place, by callee
  with counts; a line below each says where (`--no-calls` leaves them out). An inline function (`CMaths::Max`)
  always leaves a record where its code survives, a macro (`MAX`) never does: an extra `CMaths::Min`/`Max`/`Abs`
  is usually a macro in the original. A missing helper (`CVector::MagnitudeSqr`, `CEntity::GetIsTypePed`) is
  one the original called where the draft spells its code out (an extra one the other way round). Each side's
  calls are put in source order (call line, then address) and aligned by callee, since our lines aren't the
  original's; a leftover pair to one callee is a match when it's at most 2 lines apart (by the line estimated
  from the matched calls around it: the scheduler can swap calls on one line), and `moved` otherwise. Calls
  inside matched inlined calls are compared the same way and printed with `in CALLER`: those are differences in
  a header's inline body, the same in every user (repeats in one function are printed once, with a count). An inlined
  call whose code all folded away leaves no record on either side, so its absence proves nothing.
- `--frame`: `frame-shift:N` when most stack locals (`DW_OP_breg13 SP+N` locations, inlined callees' included)
  sit N bytes from the original's (a frame larger or smaller by a spill slot or a local), and `frame:N` for the N
  locals that sit elsewhere after that shift, one line each with both offsets (`-` where a side keeps it in a
  register or doesn't have it). `-v` lists every stack local.

Names are compared, not types or lines (our lines aren't the original's). A local the draft named differently
shows up as one missing and one extra: renaming it changes no code, but the DWARF's name is the source's. Functions
that agree print nothing (`-a` prints them as `OK`); `-v` adds both lists of locals with their lines. Functions with
no DWARF in the original (or not in our object) print `no DWARF`.
"""
import argparse
import os
import re
import subprocess
import sys
from collections import Counter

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


class Call:
    """One inlined call: the callee, its call line, its first address (to order calls on one line) and its DIE."""

    def __init__(self, d, die):
        self.name, self.die = d.name(die), die
        s = first_line(die.attrs.get("call_line"))
        self.line = int(s) if s.isdigit() else 0
        r = re.findall(r"\[(0x[0-9a-f]+), 0x[0-9a-f]+\)", die.attrs.get("ranges", ""))
        lo = first_line(die.attrs.get("low_pc"))
        self.low = min(int(a, 16) for a in r) if r else int(lo, 16) if lo else 0


def calls(d, node):
    """The inlined calls directly in a scope (through its blocks, not inside other inlined calls), in source order:
    by call line, then by address."""
    out = []

    def walk(n):
        for c in n.children:
            if c.tag == "lexical_block":
                walk(c)
            elif c.tag == "inlined_subroutine":
                out.append(Call(d, c))

    walk(node)
    return sorted(out, key=lambda c: (c.line, c.low))


def near(pairs, k, call, side):
    """The other side's line for call `k` of one side (`side` 0: the original's, 1: ours) that only that side
    has: the line of the closest matched call before it (after it, at the top), shifted by the same distance.
    None without matched calls."""
    if not pairs:
        return None
    before = [p for p in pairs if p[side][0] < k]
    p = before[-1] if before else pairs[0]
    return p[1 - side][1].line + call.line - p[side][1].line


def lcs(x, y):
    """The index pairs of a longest common subsequence of x and y. Not difflib's longest blocks first: a run of
    repeated calls (`CHID::CHID`'s 109 `Add(MappingPair(...))`) with two of them swapped would be aligned off by one."""
    lo = 0
    while lo < min(len(x), len(y)) and x[lo] == y[lo]:
        lo += 1
    hx, hy = len(x), len(y)
    while hx > lo and hy > lo and x[hx - 1] == y[hy - 1]:
        hx, hy = hx - 1, hy - 1
    n, m = hx - lo, hy - lo
    t = [[0] * (m + 1) for _ in range(n + 1)]  # t[i][j]: the LCS of x[lo+i:hx] and y[lo+j:hy]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            t[i][j] = t[i + 1][j + 1] + 1 if x[lo + i] == y[lo + j] else max(t[i + 1][j], t[i][j + 1])
    out, i, j = [(k, k) for k in range(lo)], 0, 0
    while i < n and j < m:
        if x[lo + i] == y[lo + j]:
            out.append((lo + i, lo + j))
            i, j = i + 1, j + 1
        elif t[i + 1][j] >= t[i][j + 1]:
            i += 1
        else:
            j += 1
    return out + [(hx + k, hy + k) for k in range(len(x) - hx)]


def compare_calls(orig, onode, ours, unode, path=()):
    """The inlined calls the original has and ours doesn't (`missing`), the other way round (`extra`), and those
    both have somewhere else (`moved`). Each side's calls are taken in source order and aligned by callee (a
    longest common subsequence): our
    lines aren't the original's, but the order is the same. Calls on one line are ordered by address, which the
    scheduler can swap, so a call left over on each side, to one callee and at most 2 lines apart (by the
    estimate), is a match too; a pair further apart is `moved`. The calls inside each pair are compared the same
    way. Returns (kind, path, callee, the original's line, ours, the other side's line estimated from the matched
    calls around a call only one side has), with None for what doesn't apply."""
    a, b = calls(orig, onode), calls(ours, unode)
    pairs = [((i, a[i]), (j, b[j])) for i, j in lcs([c.name for c in a], [c.name for c in b])]
    mi, mj = {p[0][0] for p in pairs}, {p[1][0] for p in pairs}
    miss = {i: near(pairs, i, a[i], 0) for i in range(len(a)) if i not in mi}
    extra = {j: near(pairs, j, b[j], 1) for j in range(len(b)) if j not in mj}
    out, close = [], []
    for limit in (2, None):  # the close pairs first, then the moved ones
        for i, est in list(miss.items()):
            js = [j for j in extra if b[j].name == a[i].name]
            j = min(js, key=lambda j: abs(b[j].line - est) if est is not None else 0, default=None)
            if j is None or limit is not None and (est is None or abs(b[j].line - est) > limit):
                continue
            if limit is None:
                out.append(("moved", path, a[i].name, a[i].line, b[j].line, est))
            del miss[i], extra[j]
            close.append(((i, a[i]), (j, b[j])))
    out += [("missing", path, a[i].name, a[i].line, None, est) for i, est in miss.items()]
    out += [("extra", path, b[j].name, None, b[j].line, est) for j, est in extra.items()]
    out.sort(key=lambda r: r[3] if r[3] is not None else r[5] if r[5] is not None else 0)
    for (_, x), (_, y) in pairs + close:
        out += compare_calls(orig, x.die, ours, y.die, path + (x.name,))
    return out


def frame(d, die):
    """Each parameter's and local's stack offsets (`DW_OP_breg13 SP+N` in its location), by (scope, name), with
    or without any (an empty set: kept in registers or optimised out); the scope is the chain of inlined calls
    it's in."""
    out = {}

    def walk(node, scope):
        for c in node.children:
            if c.tag in VARS:
                offs = {int(x) for x in re.findall(r"DW_OP_breg13 SP([+-]\d+)", c.attrs.get("location", ""))}
                out.setdefault((scope, d.name(c)), set()).update(offs)
            elif c.tag == "lexical_block":
                walk(c, scope)
            elif c.tag == "inlined_subroutine":
                walk(c, scope + (d.name(c),))

    walk(die, ())
    return out


def compare_frame(orig, odie, ours, udie):
    """Every stack local of either side as (scope, name, the original's offsets, ours, whether both sides have
    it), by the original's offset, and the distance most locals both keep at one offset have moved by (ours minus
    the original's)."""
    a, b = frame(orig, odie), frame(ours, udie)
    rows = [(k[0], k[1], a.get(k, set()), b.get(k, set()), k in a and k in b) for k in set(a) | set(b)
            if a.get(k) or b.get(k)]
    rows.sort(key=lambda r: (min(r[2] or r[3]), not r[2], r[1]))
    shifts = Counter(min(r[3]) - min(r[2]) for r in rows if len(r[2]) == len(r[3]) == 1)
    return rows, shifts.most_common(1)[0][0] if shifts else 0


def demangle(names):
    """Names demangled without their parameters, for printing."""
    names = sorted(set(names))
    out = subprocess.run(["llvm-cxxfilt", "-p"], input="\n".join(names), capture_output=True, text=True).stdout
    return dict(zip(names, out.split("\n")))


def sp(offs):
    return ",".join(f"sp+{o:#x}" for o in sorted(offs)) or "-"


def our_functions(path):
    """Our object's concrete subprograms by name (linkage name for C++), from a full dump (objects are small)."""
    d = Dwarf(path)
    parse(subprocess.run(["llvm-dwarfdump", "--debug-info", path], capture_output=True, text=True).stdout, d.dies)
    funcs = {}
    for die in list(d.dies.values()):
        if die.tag == "subprogram" and ("low_pc" in die.attrs or "ranges" in die.attrs):
            funcs.setdefault(d.name(die), die)
    return d, funcs


def call_lines(cs, dm):
    """The inlined calls' differences, one line each (repeats counted: the same difference inside every copy of
    an inline body is one)."""
    out = []
    for (kind, path, name, oline, uline, est), k in Counter(cs).items():
        s = f"    call {kind:7}  {dm[name]}{f' x{k}' if k > 1 else ''}  "
        if kind == "missing":
            s += f"line {oline}" + (f" (ours ~{est})" if est is not None else "")
        elif kind == "extra":
            s += f"ours line {uline}" + (f" (original ~{est})" if est is not None else "")
        else:
            s += f"line {oline}" + (f" (ours ~{est})" if est is not None else "") + f", ours line {uline}"
        out.append(s + ("  in " + " > ".join(dm[p] for p in path) if path else ""))
    return out


def call_notes(cs, dm):
    notes = []
    for kind in ("missing", "extra", "moved"):
        n = Counter(dm[c[2]] for c in cs if c[0] == kind)
        if n:
            notes.append(f"calls-{kind}:" + ",".join(f"{k}x{v}" if v > 1 else k for k, v in sorted(n.items())))
    return notes


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary", help="the original libGTASA.so")
    ap.add_argument("obj", help="our object, compiled with -g (build/cc/...)")
    ap.add_argument("-f", dest="names", action="append", help="only this function (mangled; repeatable)")
    ap.add_argument("-a", "--all", action="store_true", help="also print the functions that agree")
    ap.add_argument("-v", "--verbose", action="store_true",
                    help="print both lists of locals with their lines (and with --frame, every stack local)")
    ap.add_argument("--no-calls", dest="calls", action="store_false", help="don't compare the inlined calls")
    ap.add_argument("--frame", action="store_true", help="also compare the locals' stack offsets")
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
        cs = compare_calls(orig, odie, ours, funcs[n]) if args.calls else []
        rows, shift = compare_frame(orig, odie, ours, funcs[n]) if args.frame else ([], 0)
        moved = [r for r in rows if r[4] and {o + shift for o in r[2]} != r[3]]
        dm = demangle([c[2] for c in cs] + [p for c in cs for p in c[1]] + [s for r in rows for s in r[0]])
        notes += call_notes(cs, dm)
        if shift:
            notes.append(f"frame-shift:{shift:+d}")
        if moved:
            notes.append(f"frame:{len(moved)}")
        if not notes and not args.all:
            continue
        print(f"{n}\t" + ("\t".join(notes) if notes else "OK"))
        if args.verbose:
            print("    original: " + " ".join(f"{v.name}:{v.line}" for v in ub))
            print("    ours:     " + " ".join(f"{v.name}:{v.line}" for v in ua))
        for s in call_lines(cs, dm):
            print(s)
        for scope, name, o, u, _ in rows if args.verbose else moved:
            print(f"    frame  original {sp(o):12}  ours {sp(u):12}  " + ".".join([dm[s] for s in scope] + [name]))


if __name__ == "__main__":
    sys.exit(main())
