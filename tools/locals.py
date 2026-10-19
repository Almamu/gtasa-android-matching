#!/usr/bin/env python3
"""Print an original function's parameters and locals from the DWARF, with their types, lines and blocks.

    python tools/locals.py lib/armeabi-v7a/libGTASA.so MANGLED_NAME...

The original's DWARF keeps every function's parameters and local variables (`DW_TAG_formal_parameter`,
`DW_TAG_variable`) with the line each was declared on, nested in `DW_TAG_lexical_block`s: the names, the order
of the declarations and the block structure of the source. Each variable's type is printed too (qualifiers such as
`volatile` change the code). Inlined calls are shown by name.
"""
import argparse
import re
import subprocess
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import elfmodel  # noqa: E402


def dump(binary, address):
    out = subprocess.run(["llvm-dwarfdump", f"--lookup={address:#x}", binary], capture_output=True, text=True).stdout
    offs = [l.split(":")[0] for l in out.splitlines() if re.match(r"^0x[0-9a-f]+:\s+DW_TAG_subprogram", l)]
    if not offs:
        return None
    return subprocess.run(["llvm-dwarfdump", f"--debug-info={offs[0]}", "-c", binary], capture_output=True,
                          text=True).stdout


def summarise(text):
    lines, cur = [], None
    for l in text.splitlines():
        m = re.match(r"^0x[0-9a-f]+:(\s+)(DW_TAG_\w+)", l)
        if m:
            if cur:
                lines.append(cur)
            cur = {"depth": len(m.group(1)) // 2, "tag": m.group(2)[7:], "name": "", "line": "", "type": ""}
            continue
        a = re.match(r"^\s+(DW_AT_\w+)\s+\((.*)\)\s*$", l)
        if cur and a:
            if a.group(1) == "DW_AT_name":
                cur["name"] = a.group(2).strip('"')
            elif a.group(1) == "DW_AT_type":
                t = re.search(r'"(.*)"', a.group(2))
                cur["type"] = t.group(1) if t else ""
            elif a.group(1) == "DW_AT_decl_line":
                cur["line"] = a.group(2)
            elif a.group(1) == "DW_AT_abstract_origin" and not cur["name"]:
                n = re.search(r'"([^"]+)"', a.group(2))
                cur["name"] = n.group(1) if n else ""
    if cur:
        lines.append(cur)
    base = lines[0]["depth"] if lines else 0
    out = []
    for e in lines:
        if e["tag"] not in ("subprogram", "formal_parameter", "variable", "lexical_block", "inlined_subroutine"):
            continue
        ind = "  " * (e["depth"] - base)
        if e["tag"] == "lexical_block":
            out.append(f"{ind}{{")
        elif e["tag"] == "inlined_subroutine":
            out.append(f"{ind}inlined {e['name']}")
        elif e["tag"] == "subprogram":
            out.append(f"{ind}function, line {e['line']}")
        else:
            kind = "param" if e["tag"] == "formal_parameter" else "local"
            out.append(f"{ind}{kind} {e['name']}" + (f": {e['type']}" if e["type"] else "")
                       + (f"  (line {e['line']})" if e["line"] else ""))
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary")
    ap.add_argument("names", nargs="+")
    args = ap.parse_args()
    m = elfmodel.load(args.binary)
    addr = {s.name: s.value & ~1 for s in m.symtab if s.type == "FUNC" and s.size}
    for n in args.names:
        if n not in addr:
            print(f"{n}: not in the symbol table")
            continue
        text = dump(args.binary, addr[n])
        print(f"== {n}")
        print(summarise(text) if text else "  (no DWARF)")


if __name__ == "__main__":
    sys.exit(main())
