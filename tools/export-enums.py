#!/usr/bin/env python3
"""Writes every enum in the original's DWARF and every integer #define in src/'s headers, for other tools (gtasamf's
game values).

usage: export-enums.py [<libGTASA.so>] [-o <file>]

The enums come from the DWARF, so their names and values are the original's: from lib/armeabi-v7a/libGTASA.so if
given, else from build/split/libGTASA.so, which `make split` and `sh build/split/link.sh` make from orig/ without the
game's files (the pieces' code and data are empty; their DWARF is whole). Only enums declared in the project's own
files are written (tools/dwarf2h.py's PROJECT_ROOTS), each once however many compile units have it. The #defines come
from src/'s headers (DWARF has no macros): those whose value is a plain integer, after the same evaluation
gtasa-windows-matching's export-enums.py does.

One line per enumerator, tab-separated, after a header line that says where it came from:

    # enums gtasa-android-matching, android-2.10, revision <git rev-parse HEAD>[-dirty]
    <enum>	<enumerator>	<value>	<header>	<origin>

<enum> is the enum's qualified name (`CPed::ePedState`); an anonymous enum is `@` and its first enumerator; a
#define is `#` and its name, with the name again as the enumerator. <header> is the original's path (`Code/...`)
for an enum and the path under src/ for a #define. <origin> is `original`, except for a #define whose line says
`// real name unknown` (`invented`). The format is gtasa-windows-matching's, so the two compare name by name.
src/Code/Core/ModelIds.h's #defines (tools/model-ids.py's output) are written as `eModelId`, the enum PC's copy of that tool
writes, so the two builds' model IDs compare by name.
"""
import argparse
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import dwarf2h  # noqa: E402  (the DWARF reader: iter_cus, Ctx.qualname, decl_loc)

PROJECT, BUILD, MARKER = "gtasa-android-matching", "android-2.10", "real name unknown"
MODEL_IDS = "Code/Core/ModelIds.h"
DEFINE_RE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)(?![\w(])[ \t]+([^\n]*)$", re.M)
IDENT = re.compile(r"[A-Za-z_]\w*")
NUMBER_RE = re.compile(r"\b(0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\b")


def revision():
    def git(*args):
        return subprocess.run(["git", "-C", ROOT, *args], capture_output=True, text=True, check=True).stdout.strip()
    rev = git("rev-parse", "HEAD")
    return rev + ("-dirty" if git("status", "--porcelain", "--untracked-files=no") else "")


def dwarf_enums(lib):
    """[(key, header, line, [(name, value)])], each enum once, in header and line order."""
    seen, out = set(), []
    for cu, index in dwarf2h.iter_cus(lib):
        ctx = dwarf2h.Ctx(cu, index, None)
        for die in index.values():
            if die.tag != "DW_TAG_enumeration_type" or die.get("DW_AT_declaration"):
                continue
            kind, header, line = dwarf2h.decl_loc(die)
            if kind != "project":
                continue
            items = [(c.get("DW_AT_name"), c.get("DW_AT_const_value")) for c in die.children
                     if c.tag == "DW_TAG_enumerator"]
            if not items or any(not isinstance(v, int) for _, v in items):
                continue
            # an unsigned enumerator DWARF spells as its 32-bit pattern: give it as a signed 32-bit value
            items = [(n, v - (1 << 32) if v >= 1 << 31 else v) for n, v in items]
            key = ctx.qualname(die) if die.get("DW_AT_name") else "@" + items[0][0]
            ident = (key, header.lower(), tuple(items))  # one header can be spelled two ways (weaponInfo.h)
            if ident in seen:
                continue
            seen.add(ident)
            out.append((key, header, line, items))
    out.sort(key=lambda e: (e[1], e[2]))
    return out


def c_int(literal):
    """A C integer literal's value: hex, octal (a leading 0 and only octal digits), or decimal."""
    if literal[:2] in ("0x", "0X"):
        return int(literal, 16)
    if len(literal) > 1 and literal[0] == "0" and re.fullmatch(r"[0-7]+", literal):
        return int(literal, 8)
    return int(literal)


def evaluate(expr, env):
    e = re.sub(r"//.*$", "", expr).strip()
    e = re.sub(r"/\*.*?\*/", " ", e)
    e = NUMBER_RE.sub(lambda m: str(c_int(m.group(1))), e)
    if not e or re.search(r"[^\w\s()+\-*/%<>&|^~]", e):
        return None
    names = {}
    for name in set(IDENT.findall(e)):
        if name not in env:
            return None
        names[name] = env[name]
    try:
        v = eval(e.replace("/", "//"), {"__builtins__": {}}, names)
    except Exception:
        return None
    if not isinstance(v, int):
        return None
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v & 0x80000000 else v


def src_defines(enum_env):
    """[(name, value, header, invented)] for src/'s headers' integer #defines."""
    found = []
    src = os.path.join(ROOT, "src")
    for dp, dn, fn in os.walk(src):
        dn.sort()
        for f in sorted(fn):
            if not f.endswith((".h", ".hpp")):
                continue
            path = os.path.join(dp, f)
            rel = os.path.relpath(path, src).replace(os.sep, "/")
            with open(path, encoding="utf-8", errors="replace") as fh:
                text = fh.read()
            for m in DEFINE_RE.finditer(text):
                found.append((m.group(1), m.group(2), rel, MARKER in m.group(2)))
    env, values, pending, changed = dict(enum_env), {}, list(found), True
    while changed:
        changed, rest = False, []
        for item in pending:
            v = evaluate(item[1], env)
            if v is None:
                rest.append(item)
            else:
                env.setdefault(item[0], v)
                values.setdefault(item[0], (v, item[2], item[3]))
                changed = True
        pending = rest
    return [(n, v, rel, inv) for n, (v, rel, inv) in values.items()]


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("lib", nargs="?", help="libGTASA.so with the original's DWARF (default: build/split/libGTASA.so)")
    ap.add_argument("-o", "--output", help="file to write (default: stdout)")
    args = ap.parse_args()
    lib = args.lib or os.path.join(ROOT, "build", "split", "libGTASA.so")
    if not os.path.exists(lib):
        sys.exit(f"export-enums.py: {lib} doesn't exist: run `make split` and `sh build/split/link.sh`, or give "
                 "lib/armeabi-v7a/libGTASA.so")
    enums = dwarf_enums(lib)
    enum_env = {}
    for _, _, _, items in enums:
        for n, v in items:
            enum_env.setdefault(n, v)
    lines = [f"# enums {PROJECT}, {BUILD}, revision {revision()}"]
    for key, header, _, items in enums:
        lines.extend(f"{key}\t{n}\t{v}\t{header}\toriginal" for n, v in items)
    defines = sorted(src_defines(enum_env), key=lambda d: d[2])
    # ModelIds.h is tools/model-ids.py's, as on PC, where it writes enum eModelId: its #defines are written as
    # that enum, so the two builds' model IDs compare by name
    lines.extend(f"{'eModelId' if rel == MODEL_IDS else '#' + n}\t{n}\t{v}\t{rel}\t{'invented' if inv else 'original'}"
                 for n, v, rel, inv in defines)
    text = "\n".join(lines) + "\n"
    if args.output:
        with open(args.output, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
    else:
        sys.stdout.write(text)
    print(f"export-enums.py: {sum(len(e[3]) for e in enums)} enumerators in {len(enums)} enums, "
          f"{len(defines)} defines", file=sys.stderr)


if __name__ == "__main__":
    main()
