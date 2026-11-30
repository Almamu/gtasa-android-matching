#!/usr/bin/env python3
"""Compare the parameter and local names and types of header-declared functions in our objects with the original's.

    python tools/inlinecmp.py lib/armeabi-v7a/libGTASA.so [build/cc | OBJ.o ...] [--header PATH_SUBSTR] [--all]
        [--no-typedefs] [-j N]
    python tools/inlinecmp.py lib/arm64-v8a/libGTASA.so [build/arm64/cc ...]

`tools/dwcmp.py` compares one object's functions with the original's, but not an inline function's own parameter
and local names (its `inlined-missing:` covers locals only, by name), and a header inline that is only ever
inlined has no function of its own to compare. Its names live on its abstract DIE (`DW_AT_inline`), which every
inlined copy refers to, or on its out-of-line copy: those are the source's names (`CVector(float x, float y,
float z)` at Vector.h:22). This collects, from the whole original and from every object of ours (`build/cc` by
default, `build/arm64/cc` for the arm64 binary; or the directories and objects given), every subprogram DIE that
carries names: abstract origins and plain out-of-line definitions (concrete DIEs with an abstract origin only
point back to one), keyed by linkage name (a definition without one through its `DW_AT_specification`). For the
functions both sides have and the original declares in a project header (`.h`, not a `.cpp` and not the NDK's
headers; `--all` takes every file), it prints, grouped by the original's header and line:

- `params:` another parameter list (names, in order; an unnamed one is `?`).
- `only in the original:` / `only in ours:` locals (`DW_TAG_variable`s of the body and its blocks, not those of
  the inlines it calls) one side declares and the other doesn't, with their types: a different body (a temporary
  the original writes, a loop counter where ours has none) or a name ours spells otherwise.
- `type!` a parameter or local both have, of another type (typedefs by name: `int8` and `bool`, `CTask *` and
  `CTaskComplex *`). `(typedef only)`: the same type spelled through another typedef (`Int32` against `int`),
  `(const only)`: another `const`; `--no-typedefs` leaves those two out.

Each side's copies of a function (one per compile unit that emitted one) are merged: a local any copy declares
counts. `--header` keeps the functions whose header path contains the text (`--header Task/`,
`--header PtrList.h`; case-insensitive). The original's table is cached in `build/.cache` (the first run takes
about a minute), each object's by its size and time, so a run after a rebuild takes seconds.

Renaming a header inline's parameters or locals changes no code, but changes the DWARF of every unit that inlines
it: check a sample with `tools/dwcmp.py -a --types` (`docs/workflow.md#intent`). A body difference (a local only
one side has) can change code; fix those one at a time with `make` and `make ARCH=arm64`.
"""
import argparse
import multiprocessing
import os
import pickle
import posixpath
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import elfmodel  # noqa: E402
from dwcmp import type_text  # noqa: E402
from locals import Dwarf, first_line, parse  # noqa: E402
from units import tree_path  # noqa: E402

VERSION = 1  # bump when what `collect` records changes (invalidates the caches)
CU = re.compile(r"^0x[0-9a-f]+: DW_TAG_compile_unit")
SYSTEM = ("android-ndk", "nvpack/", "/nix/store/")


class Unit(Dwarf):
    """One compile unit's DIEs, parsed from its dump; references outside it resolve to nothing."""

    def __init__(self, text):
        super().__init__(None)
        parse(text, self.dies)

    def get(self, off):
        return self.dies.get(off)


def source_file(v):
    """A `DW_AT_decl_file` as a path in the source tree (`Code/Maths/Vector.h`), or None for the NDK's headers and
    anything else outside the project."""
    m = re.search(r'"(.*)"', v or "")
    if not m:
        return None
    p = m.group(1).replace("\\", "/")
    if any(s in p.lower() for s in SYSTEM):
        return None
    if "/src/" in p:  # ours: <worktree>/src/Code/Vehicles/../Core/Pad.h
        return posixpath.normpath(p[p.rindex("/src/") + 5:])
    return tree_path(p)


def collect(text):
    """Every named subprogram of one compile unit's dump: {linkage name: (file, line, params, locals)}, params a
    tuple of (name, types) and locals a list of (name, types), `types` the triple `dwcmp.type_text` gives (as
    spelled, typedefs resolved, and `const` dropped too)."""
    d = Unit(text)
    out = {}
    for die in d.dies.values():
        if die.tag != "subprogram" or "declaration" in die.attrs or "abstract_origin" in die.attrs:
            continue
        key = d.name(die)  # the linkage name, through the specification
        f = source_file(d.attr(die, "decl_file"))
        line = first_line(d.attr(die, "decl_line"))
        params, lcls = [], []

        def types(v):
            off = v.ref("type")
            return tuple(type_text(d, off, strip) for strip in (0, 1, 2))

        def walk(node, top):
            for c in node.children:
                if c.tag == "lexical_block":
                    walk(c, False)
                elif c.tag in ("formal_parameter", "variable") and "abstract_origin" not in c.attrs:
                    if "artificial" in c.attrs:
                        continue
                    m = re.search(r'"(.*)"', c.attrs.get("name", ""))
                    name = m.group(1) if m else "?"
                    if c.tag == "formal_parameter" and top:
                        params.append((name, types(c)))
                    else:
                        lcls.append((name, types(c)))

        walk(die, True)
        if key:
            out.setdefault(key, []).append((f, int(line) if line.isdigit() else 0, tuple(params), lcls))
    return out


def units(binary):
    """The text of each compile unit of `llvm-dwarfdump --debug-info binary`, one at a time."""
    p = subprocess.Popen(["llvm-dwarfdump", "--debug-info", binary], stdout=subprocess.PIPE, text=True,
                         bufsize=1 << 20)
    buf = []
    for line in p.stdout:
        if CU.match(line) and buf:
            yield "".join(buf)
            buf = []
        buf.append(line)
    if buf:
        yield "".join(buf)
    p.wait()


def merge(tables):
    """Fold per-unit tables into {key: Func}."""
    out = {}
    for t in tables:
        for key, recs in t.items():
            for f, line, params, lcls in recs:
                fn = out.get(key)
                if fn is None:
                    fn = out[key] = Func()
                fn.add(f, line, params, lcls)
    return out


class Func:
    """One function's parameters and locals over all its copies."""

    def __init__(self):
        self.file, self.line, self.names, self.vars, self.locals = None, 0, set(), {}, set()

    def add(self, f, line, params, lcls):
        if f and not self.file:
            self.file, self.line = f, line
        self.names.add(tuple(n for n, _ in params))
        for n, t in list(params) + list(lcls):
            self.vars.setdefault(n, set()).add(t)
        for n, _ in lcls:
            self.locals.add(n)


def collect_file(path):
    text = subprocess.run(["llvm-dwarfdump", "--debug-info", path], capture_output=True, text=True).stdout
    tables = [collect(t) for t in re.split(r"(?m)^(?=0x[0-9a-f]+: DW_TAG_compile_unit)", text) if t.strip()]
    return path, tables


def cache_dir():
    d = os.path.join("build", ".cache")
    os.makedirs(d, exist_ok=True)
    return d


def original(binary, jobs):
    st = os.stat(binary)
    arch = os.path.basename(os.path.dirname(os.path.abspath(binary)))
    cache = os.path.join(cache_dir(), f"inlinecmp-{VERSION}-{arch}-{os.path.basename(binary)}-{st.st_size}-"
                                      f"{int(st.st_mtime)}.pickle")
    if os.path.exists(cache):
        with open(cache, "rb") as f:
            return pickle.load(f)
    with multiprocessing.Pool(jobs) as pool:
        tables = list(pool.imap(collect, units(binary), chunksize=4))
    funcs = merge(tables)
    with open(cache, "wb") as f:
        pickle.dump(funcs, f)
    return funcs


def ours(paths, arch, jobs):
    objs = []
    for p in paths:
        if os.path.isdir(p):
            for root, _, files in os.walk(p):
                objs += [os.path.join(root, f) for f in files if f.endswith(".o")]
        else:
            objs.append(p)
    cache = os.path.join(cache_dir(), f"inlinecmp-{VERSION}-ours-{arch}.pickle")
    old = {}
    if os.path.exists(cache):
        with open(cache, "rb") as f:
            old = pickle.load(f)
    stamp = {o: (os.stat(o).st_size, os.stat(o).st_mtime_ns) for o in objs}
    todo = [o for o in objs if o not in old or old[o][0] != stamp[o]]
    if todo:
        with multiprocessing.Pool(jobs) as pool:
            for path, tables in pool.imap_unordered(collect_file, todo):
                old[path] = (stamp[path], tables)
        with open(cache, "wb") as f:
            pickle.dump(old, f)
    return merge(t for o in objs for t in old[o][1])


def type_kind(a, b):
    """How two sets of type triples differ: None (they don't), `types`, `consts` or `typedefs`."""
    if {t[0] for t in a} == {t[0] for t in b}:
        return None
    if {t[1] for t in a} == {t[1] for t in b}:
        return "typedefs"
    if {t[2] for t in a} == {t[2] for t in b}:
        return "consts"
    return "types"


def params_text(lists):
    """Each parameter list a side's copies have, `(x, y, z)`, joined by ` / ` when they disagree."""
    return " / ".join("(" + ", ".join(names) + ")" for names in sorted(lists))


def spell(ts):
    return " | ".join(sorted({t[0] for t in ts}))


def compare(o, u, typedefs):
    """The lines describing how our `u` differs from the original's `o`."""
    out = []
    if o.names != u.names:
        out.append(f"params: original {params_text(o.names)}, ours {params_text(u.names)}")
    only_o = sorted(o.locals - u.locals - {n for ns in u.names for n in ns})
    only_u = sorted(u.locals - o.locals - {n for ns in o.names for n in ns})
    if only_o:
        out.append("only in the original: " + ", ".join(f"{n} ({spell(o.vars[n])})" for n in only_o))
    if only_u:
        out.append("only in ours: " + ", ".join(f"{n} ({spell(u.vars[n])})" for n in only_u))
    for n in sorted(set(o.vars) & set(u.vars)):
        kind = type_kind(o.vars[n], u.vars[n])
        if kind is None or (kind != "types" and not typedefs):
            continue
        note = {"typedefs": "  (typedef only)", "consts": "  (const only)"}.get(kind, "")
        out.append(f"type! {n}: original {spell(o.vars[n])} / ours {spell(u.vars[n])}{note}")
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary", help="the original libGTASA.so")
    ap.add_argument("objs", nargs="*", help="our objects or directories of them (default build/cc, build/arm64/cc)")
    ap.add_argument("--header", action="append", help="only functions whose header path contains this (repeatable)")
    ap.add_argument("--all", action="store_true", help="every project file, not only headers")
    ap.add_argument("--no-typedefs", dest="typedefs", action="store_false",
                    help="leave out types that differ only in a typedef's spelling or a `const`")
    ap.add_argument("-j", "--jobs", type=int, default=8)
    args = ap.parse_args()
    arm64 = elfmodel.is_arm64(args.binary)
    objs = args.objs or [os.path.join("build", "arm64", "cc") if arm64 else os.path.join("build", "cc")]
    orig = original(args.binary, args.jobs)
    mine = ours(objs, "arm64" if arm64 else "armv7", args.jobs)
    rows = []
    for key in set(orig) & set(mine):
        o, u = orig[key], mine[key]
        if not o.file or (not args.all and not o.file.lower().endswith((".h", ".hpp", ".inl"))):
            continue
        if args.header and not any(h.lower() in o.file.lower() for h in args.header):
            continue
        lines = compare(o, u, args.typedefs)
        if lines:
            rows.append((o.file, o.line, key, lines))
    names = [r[2] for r in rows]
    dm = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True).stdout.split("\n")
    dm = dict(zip(names, dm))
    groups = {}  # a template's instances with the same differences are printed once
    for f, line, key, lines in sorted(rows, key=lambda r: (r[0].lower(), r[1], dm.get(r[2]) or r[2])):
        groups.setdefault((f.lower(), line, tuple(lines)), (f, []))[1].append(dm.get(key) or key)
    for (_, line, lines), (f, fns) in groups.items():
        more = f"  (and {len(fns) - 1} more instances)" if len(fns) > 1 else ""
        print(f"{f}:{line}  {fns[0]}{more}")
        for x in lines:
            print("    " + x)
    print(f"{len(rows)} functions differ", file=sys.stderr)


if __name__ == "__main__":
    import inlinecmp  # so the caches pickle inlinecmp.Func, not __main__.Func

    inlinecmp.main()
