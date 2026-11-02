#!/usr/bin/env python3
"""Write the progress report for decompilati.onl (docs/progress-tracking.md).

    python tools/report.py lib/armeabi-v7a/libGTASA.so -o build/report.json [--format objdiff|native] [--summary]

Counts every function of the original by its symbol size (unique addresses, Thumb bit cleared) and assigns it to
the original object whose code ranges hold it (config/units.csv). A function is matching when its unit builds from
src/ (or, for OpenALSoftInt.c, whose alConfigMob.c is counted, from thirdparty/: config/thirdparty.csv) and it isn't
listed in config/nonmatching.csv; the listed ones are non-matching (same size, decompiled, taken from the
original). Only run it after `make` reported the library identical: that's what makes "builds from src/"
mean "matches". A unit still linked from its piece counts the functions of its wip/ draft that match the original's
(--wip-matching, from tools/funcdiff.py --matching); they never count as linked.

Areas follow the source tree: Game (by directory, then file), RenderWare (by SDK directory, then file) and Platform
(OSWrapper, NVIDIA, OpenAL). Third-party code with available source and the CRT stubs are left out, as are the
sourceable NVIDIA helpers compiled into the OS wrapper's unity build (OSWrapperInt.cpp) and everything in
OpenALSoftInt.c but alConfigMob.c: those two are split by the file each function was defined in (the DWARF).

Two formats. "objdiff" (the default) is objdiff's report JSON, the only one decompilati.onl's GitHub App reads from a
workflow artifact: one category per top-level area, one unit per file (named by its path in the area), and the
non-matching bytes as the fuzzy-match percentage above the matched code. "native" is decompilati.onl's own format, for
its API: the full area tree (area, directory, file).
"""
import argparse
import bisect
import collections
import csv
import json
import os
import re
import subprocess
import sys

# The NVIDIA files compiled into OSWrapperInt.cpp: counted (no usable source) or left out (built from source).
NVIDIA_COUNTED = ("nv_event", "nv_syscaps", "nv_util", "nv_file", "nv_apk_file")
NVIDIA_SOURCEABLE = ("nv_glesutil", "nv_hhdds", "nv_log", "nv_math", "nv_shader", "nv_thread")
MIXED = {"Code/Android/OSWrapperInt.cpp", "Code/Android/OpenALSoftInt.c"}

DIE = re.compile(r"^(0x[0-9a-f]+):\s+(DW_TAG_\w+)")
ATTR = re.compile(r"^\s+(DW_AT_\w+)\s+\((.*)\)\s*$")


def run(*cmd):
    return subprocess.run(cmd, check=True, capture_output=True, text=True, env=dict(os.environ, LC_ALL="C")).stdout


def functions(binary):
    """{address: (size, name)} for every function in .symtab, one entry per address (the first name in the table)."""
    out = {}
    for line in run("readelf", "-sW", binary).splitlines():
        f = line.split()
        if len(f) < 8 or f[3] != "FUNC" or f[6] == "UND":
            continue
        size = int(f[2], 0) if f[2].startswith("0x") else int(f[2])
        if size == 0:
            continue
        addr = int(f[1], 16) & ~1
        out.setdefault(addr, (size, f[7]))
    return out


def defining_files(binary):
    """{address: file} for every function definition in the DWARF with a low_pc, its file taken from the DIE itself
    or from the DIEs it refers to (DW_AT_specification for a member's declaration, DW_AT_abstract_origin for an
    inline function's out-of-line copy)."""
    file_of = {}  # DIE offset -> its own decl_file
    link_of = {}  # DIE offset -> the DIE it specifies or instantiates
    defs = []  # (address, DIE offset)
    proc = subprocess.Popen(["llvm-dwarfdump", "--debug-info", binary], stdout=subprocess.PIPE, text=True,
                            errors="replace", bufsize=1 << 20, env=dict(os.environ, LC_ALL="C"))
    cur = None

    def flush(d):
        if not d or d["tag"] != "DW_TAG_subprogram":
            return
        a = d["attrs"]
        if "DW_AT_decl_file" in a:
            file_of[d["off"]] = a["DW_AT_decl_file"].strip('"')
        for attr in ("DW_AT_specification", "DW_AT_abstract_origin"):
            m = re.match(r"\s*(0x[0-9a-f]+)", a.get(attr, ""))
            if m:
                link_of[d["off"]] = int(m.group(1), 16)
                break
        if "DW_AT_low_pc" in a and "DW_AT_declaration" not in a:
            defs.append((int(a["DW_AT_low_pc"], 16) & ~1, d["off"]))

    for line in proc.stdout:
        m = DIE.match(line)
        if m:
            flush(cur)
            cur = {"off": int(m.group(1), 16), "tag": m.group(2), "attrs": {}}
            continue
        if cur is not None:
            m = ATTR.match(line)
            if m:
                cur["attrs"][m.group(1)] = m.group(2)
    flush(cur)
    proc.wait()
    out = {}
    for addr, off in defs:
        for _ in range(4):
            if off in file_of:
                out[addr] = file_of[off].replace("\\", "/")
                break
            if off not in link_of:
                break
            off = link_of[off]
    return out


def owners(units):
    """Sorted (start, end, unit) code ranges."""
    ranges = []
    for u in units:
        for r in u["text_ranges"].split():
            lo, hi = (int(x, 16) for x in r.split("-"))
            ranges.append((lo, hi, u))
    ranges.sort(key=lambda r: r[0])
    return ranges


def area_path(unit, file):
    """The area path for a function of this unit (file: where the DWARF says it was defined, for mixed units), or
    None if it isn't counted."""
    src, area = unit["source"], unit["area"]
    if src == "Code/Android/OSWrapperInt.cpp":
        for nv in NVIDIA_SOURCEABLE:
            if f"/{nv}/" in (file or ""):
                return None
        for nv in NVIDIA_COUNTED:
            if f"/{nv}/" in (file or ""):
                return ("Platform", "NVIDIA", os.path.basename(file))
        return ("Platform", "OSWrapper", "OSWrapperInt.cpp")
    if src == "Code/Android/OpenALSoftInt.c":
        if file and os.path.basename(file) == "alConfigMob.c":
            return ("Platform", "OpenAL", "alConfigMob.c")
        return None
    if area == "game":
        parts = src.split("/")
        if parts[0] == "Code":
            parts = parts[1:]
        return ("Game",) + ((parts[0], "/".join(parts[1:])) if len(parts) > 1 else (parts[0],))
    if area == "renderware":
        parts = src.split("/")
        if parts[:2] == ["RWMBR", "SDK"]:
            parts = parts[2:]
        return ("RenderWare",) + ((parts[0], "/".join(parts[1:])) if len(parts) > 1 else (parts[0],))
    if area == "platform":
        parts = src.split("/")
        return ("Platform", parts[0], "/".join(parts[1:]) or parts[0])
    return None  # thirdparty, ndk


def measures(c, linked):
    """objdiff's measures for these totals: decompilati.onl reads non-matching as fuzzy_match_percent of the total
    minus the matched code."""
    total = c["total"]
    return {
        "fuzzy_match_percent": 100.0 * (c["matching"] + c["non_matching"]) / total if total else 0.0,
        "total_code": total,
        "matched_code": c["matching"],
        "complete_code": linked,
        "total_functions": c["functions"],
        "matched_functions": c["functions_matching"],
    }


def objdiff_report(leaf, linked, order):
    """The report as objdiff writes it: units (one per file) tagged with their top-level area's category."""
    units, per_area, per_area_linked = [], collections.defaultdict(collections.Counter), collections.Counter()
    for path in sorted(leaf, key=lambda p: (order.index(p[0]), p[1:])):
        c = leaf[path]
        units.append({"name": "/".join(path[1:]), "measures": measures(c, linked[path]),
                      "metadata": {"progress_categories": [path[0].lower()]}})
        per_area[path[0]].update(c)
        per_area_linked[path[0]] += linked[path]
    total = collections.Counter()
    for c in per_area.values():
        total.update(c)
    return {
        "measures": measures(total, sum(per_area_linked.values())),
        "units": units,
        "categories": [{"id": a.lower(), "name": a, "measures": measures(per_area[a], per_area_linked[a])}
                       for a in order if a in per_area],
    }


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary")
    ap.add_argument("-o", "--output", default="build/report.json")
    ap.add_argument("--units", default="config/units.csv")
    ap.add_argument("--nonmatching", default="config/nonmatching.csv")
    ap.add_argument("--src", default="src")
    ap.add_argument("--wip-matching", help="CSV of the wip/ drafts' matching functions (object, function)")
    ap.add_argument("--summary", action="store_true", help="also print the totals per top-level area")
    ap.add_argument("--format", choices=("objdiff", "native"), default="objdiff",
                    help="objdiff's report (what the GitHub App imports) or decompilati.onl's own (default: objdiff)")
    args = ap.parse_args()

    with open(args.units) as f:
        units = list(csv.DictReader(f))
    with open(args.nonmatching) as f:
        nonmatching = {(r["object"], r["function"]) for r in csv.DictReader(f)}
    wip_matching = set()
    if args.wip_matching:
        with open(args.wip_matching) as f:
            wip_matching = {(r["object"], r["function"]) for r in csv.DictReader(f)}
    ranges = owners(units)
    starts = [r[0] for r in ranges]
    funcs = functions(args.binary)
    files = defining_files(args.binary) if any(u["source"] in MIXED for u in units) else {}

    # third-party units linked from thirdparty/ (config/thirdparty.csv): only a mixed one has counted functions
    # (OpenALSoftInt.c's alConfigMob.c, whose source is under src/ and included by the unity build's wrapper)
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import configure
    vendored = configure.thirdparty_sources(os.path.join(os.path.dirname(args.units), "thirdparty.csv"))

    def built(u):
        if not u["source"]:
            return False
        if u["area"] == "thirdparty" and configure.thirdparty_source(vendored, u["source"]):
            return True
        return os.path.isfile(os.path.join(args.src, u["source"]))

    # (area path, unit, size, name) for every counted function
    counted = []
    for addr, (size, name) in sorted(funcs.items()):
        i = bisect.bisect_right(starts, addr) - 1
        if i < 0 or not (ranges[i][0] <= addr < ranges[i][1]):
            continue  # outside every object: CRT stubs
        u = ranges[i][2]
        path = area_path(u, files.get(addr))
        if path is not None:
            counted.append((path, u, size, name))
    # a unit is linked when it builds from src/ with nothing taken from the original
    partial = {u["object"] for _, u, _, name in counted if (u["object"], name) in nonmatching}
    leaf = collections.defaultdict(collections.Counter)
    linked = collections.Counter()
    for path, u, size, name in counted:
        c = leaf[path]
        c["total"] += size
        c["functions"] += 1
        if not built(u):
            if (u["object"], name) in wip_matching:
                c["matching"] += size
                c["functions_matching"] += 1
            continue
        if (u["object"], name) in nonmatching:
            c["non_matching"] += size
        else:
            c["matching"] += size
            c["functions_matching"] += 1
            if u["object"] not in partial:
                linked[path] += size

    tree = {}
    for path, c in leaf.items():
        d = tree
        for p in path[:-1]:
            d = d.setdefault(p, {})
        d[path[-1]] = (c, linked[path])

    def build(name, d):
        if isinstance(d, tuple):
            c, lk = d
            code = {"total": c["total"], "matching": c["matching"], "non_matching": c["non_matching"]}
            if lk:
                code["linked"] = lk
            return {"name": name, "code": code}
        children = [build(k, v) for k, v in sorted(d.items())]
        out = {"name": name, "children": children}
        code = collections.Counter()
        for ch in children:
            code.update(ch["code"])
        out["code"] = {"total": code["total"], "matching": code["matching"], "non_matching": code["non_matching"]}
        if code["linked"]:
            out["code"]["linked"] = code["linked"]
        return out

    order = ["Game", "RenderWare", "Platform"]
    areas = [build(k, tree[k]) for k in order if k in tree]
    total = collections.Counter()
    for a in areas:
        total.update(a["code"])
    report = {
        "unit": "bytes",
        "code": {"total": total["total"], "matching": total["matching"], "non_matching": total["non_matching"],
                 "linked": total["linked"]},
        "functions": {"total": sum(c["functions"] for c in leaf.values()),
                      "matching": sum(c["functions_matching"] for c in leaf.values())},
        "layout": "treemap",
        "areas": areas,
    }
    if os.environ.get("GITHUB_SHA"):
        report["commit"] = os.environ["GITHUB_SHA"]
    os.makedirs(os.path.dirname(args.output) or ".", exist_ok=True)
    with open(args.output, "w") as f:
        json.dump(report if args.format == "native" else objdiff_report(leaf, linked, order), f, indent=1)
    if args.summary:
        print(f"total\t{report['functions']['matching']}/{report['functions']['total']} functions\t"
              f"{total['matching']:,}/{total['total']:,} bytes matching, {total['non_matching']:,} non-matching, "
              f"{total['linked']:,} linked")
        for a in areas:
            n = sum(c["functions"] for p, c in leaf.items() if p[0] == a["name"])
            print(f"{a['name']}\t{n} functions\t{a['code']['total']:,} bytes\t{a['code']['matching']:,} matching")


if __name__ == "__main__":
    sys.exit(main())
