#!/usr/bin/env python3
"""Write the Makefile's per-unit rules (build/units.mk) from config/units.csv.

    python tools/configure.py [config/units.csv] [-o build/units.mk] [--prebuilt DIR]

Every game object of the original link becomes build/obj/<its original path>
(ARM-Android-NVIDIA/OSWFinalRelease/General.o): compiled with tools/cc.sh when its source exists under src/
(src/Code/Core/General.cpp) into build/cc and given its piece's debug info by tools/graft.py, copied from its piece in
build/split/obj otherwise. Each object depends on a mode file
(build/units/<object>.mode, "src" or "piece") that's only rewritten when the mode changes, so adding or removing a
source rebuilds just that object.

Compiling (build/cc, `make compile`) needs only src/ and the NDK; grafting and linking need the original's pieces.
With --prebuilt DIR the compiled objects are taken from DIR/<object> instead of compiled, for CI's trusted half,
which links objects a pull request's untrusted half compiled (docs/workflow.md#ci). config/nonmatching.csv may
come from that pull request too, so its rows are checked before they reach a recipe.
"""
import argparse
import csv
import os
import re
import sys

SRC = "src"
BUILD = "build"
# third-party headers the game's own sources include, by source directory: the upstream trees that
# tools/fetch-thirdparty.sh sets up with the game's configuration (Code/jpeg/jpeg.cpp includes libjpeg's jpeglib.h)
INCLUDES = {"Code/jpeg/": [f"{BUILD}/thirdparty/jpeg-6b"]}


def esc(path):
    """A path in a make target or prerequisite (one original file name has a space: "WidgetButtonVCShoot .cpp")."""
    return path.replace(" ", "\\ ")


def write_if_changed(path, text):
    try:
        with open(path) as f:
            if f.read() == text:
                return
    except OSError:
        pass
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        f.write(text)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("units", nargs="?", default="config/units.csv")
    ap.add_argument("-o", "--out", default=f"{BUILD}/units.mk")
    ap.add_argument("--prebuilt", metavar="DIR", help="take the compiled objects from DIR/<object>")
    args = ap.parse_args()

    with open(args.units) as f:
        units = [u for u in csv.DictReader(f) if u["area"] != "ndk"]
    # functions of decompiled units that don't match yet, taken from their pieces (tools/graft.py --from-piece)
    nonmatching = {}
    with open(os.path.join(os.path.dirname(args.units), "nonmatching.csv")) as f:
        for r in csv.DictReader(f):
            nonmatching.setdefault(r["object"], []).append(r["function"])
    known = {u["object"] for u in units}
    for obj, funcs in nonmatching.items():
        bad = [f for f in funcs if not re.fullmatch(r"[A-Za-z0-9_]+", f)]
        if obj not in known or bad:
            sys.exit(f"config/nonmatching.csv: {obj}: unknown object or bad function name {bad}")
    objs, rules, decompiled, ccobjs = [], [], [], []
    for u in units:
        obj = f"{BUILD}/obj/{u['object']}"
        mode_file = f"{BUILD}/units/{u['object']}.mode"
        objs.append(esc(obj))
        src = f"{SRC}/{u['source']}" if u["source"] else None
        if src and os.path.isfile(src):
            decompiled.append(esc(obj))
            write_if_changed(mode_file, "src\n")
            opts = (["--lib"] if u["area"] == "thirdparty" else []) + ([f"--{u['language']}"] if u["language"] else [])
            incs = "".join(f" -I{d}" for prefix, dirs in INCLUDES.items() if u["source"].startswith(prefix) for d in dirs)
            compiled = f"{BUILD}/cc/{u['object']}"
            ccobjs.append(esc(compiled))
            taken = "".join(f" --from-piece {f}" for f in nonmatching.get(u["object"], ()))
            if args.prebuilt:
                prebuilt = esc(os.path.join(args.prebuilt, u["object"]))
                rules.append(f"{esc(compiled)}: {prebuilt} {esc(mode_file)}\n"
                             f"\t@mkdir -p '$(@D)'\n\tcp '$<' '$@'\n")
            else:
                rules.append(f"{esc(compiled)}: {esc(src)} {esc(mode_file)} tools/cc.sh\n"
                             f"\ttools/cc.sh {' '.join(opts)} '$<' '$@' -I{SRC}{incs} -MMD -MP -MF '$@.d' -MQ '$@'\n")
            rules.append(f"{esc(obj)}: {esc(compiled)} tools/graft.py config/nonmatching.csv $(SPLIT_STAMP)\n"
                         f"\t$(PY) tools/graft.py '$<' '$(SPLIT)/obj/{u['object']}' '$@'{taken}\n")
        else:
            write_if_changed(mode_file, "piece\n")
            rules.append(f"{esc(obj)}: $(SPLIT_STAMP) {esc(mode_file)}\n\t@mkdir -p '$(@D)'\n"
                         f"\tcp '$(SPLIT)/obj/{u['object']}' '$@'\n")
    late = f"{BUILD}/obj/late_commons.o"
    rules.append(f"{late}: $(SPLIT_STAMP)\n\t@mkdir -p $(@D)\n\tcp $(SPLIT)/obj/late_commons.o $@\n")
    text = ["# Written by tools/configure.py from config/units.csv; don't edit.\n",
            "OBJS := \\\n" + "".join(f"  {o} \\\n" for o in objs + [late]) + "\n",
            "DECOMPILED := \\\n" + "".join(f"  {o} \\\n" for o in decompiled) + "\n",
            "CC_OBJS := \\\n" + "".join(f"  {o} \\\n" for o in ccobjs) + "\n",
            *rules]
    write_if_changed(args.out, "\n".join(text))
    # the compiled objects, for tools/funcdiff.py --list when the library doesn't match
    write_if_changed(os.path.join(os.path.dirname(args.out), "decompiled.txt"),
                     "".join(f"{BUILD}/cc/{u['object']}\t{' '.join(nonmatching.get(u['object'], ()))}\n"
                             for u in units if u["source"] and os.path.isfile(f"{SRC}/{u['source']}")))
    print(f"{args.out}: {len(objs)} units, {len(decompiled)} from source")


if __name__ == "__main__":
    main()
