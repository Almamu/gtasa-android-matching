#!/usr/bin/env python3
"""Prepare an Android game build's link from the matching build's (toolkit/game.mk, task T065).

    gamelink.py --objdir build/obj --link build/split/link.sh --out-dir build/game/armv7 --wrapflags FILE
                --abi armeabi-v7a [--units config/units.csv] [--replace SOURCE=OBJECT ...] TOOLKIT_OBJECT...

writes into OUT_DIR:
    obj/          the matching build's object tree as symbolic links (nothing is copied or changed), with each
                  --replace unit's object (by its source under src/, config/units.csv's source column) swapped for the
                  given one: toolkit/patches/' patched units
    link.sh       the matching build's link script with the toolkit's objects, the NDK's libc++ (the toolkit's
                  std::string and std::vector need its out-of-line parts; the original links none) and the --wrap flags
                  added before its library paths; run as `link.sh OUT_DIR/obj OUT.so`
    objects.txt   every object the link reads, one per line, for tools/wrapcheck.py
"""
import argparse
import csv
import os
import shutil
import sys


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--objdir", required=True)
    parser.add_argument("--link", required=True)
    parser.add_argument("--out-dir", required=True)
    parser.add_argument("--wrapflags", required=True)
    parser.add_argument("--abi", required=True)
    parser.add_argument("--units", default=None)
    parser.add_argument("--replace", action="append", default=[])
    parser.add_argument("--checkdir", required=True, help="the compiled units (build/cc): what tools/wrapcheck.py reads")
    parser.add_argument("objects", nargs="+")
    args = parser.parse_args(argv[1:])

    units = args.units or ("config/units-arm64.csv" if args.abi == "arm64-v8a" else "config/units.csv")
    with open(units, newline="") as f:
        by_source = {row["source"]: row["object"] for row in csv.DictReader(f) if row["source"]}
    replace = {}
    for item in args.replace:
        source, _, obj = item.partition("=")
        if source not in by_source:
            sys.exit(f"gamelink.py: {source} isn't a unit in {units}")
        replace[by_source[source]] = os.path.abspath(obj)

    objdir = os.path.abspath(args.objdir)
    tree = os.path.join(args.out_dir, "obj")
    shutil.rmtree(tree, ignore_errors=True)
    listed = []
    for folder, _, files in os.walk(objdir):
        for name in files:
            full = os.path.join(folder, name)
            rel = os.path.relpath(full, objdir)
            dest = os.path.join(tree, rel)
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            replaced = rel in replace
            target = replace.pop(rel, full)
            os.symlink(target, dest)
            # the check reads each unit as compiled (the matching build's objects carry the original's DWARF
            # slices, which don't read on their own); the pieces without a source call none of the hooks' functions
            # from their own objects, as the original doesn't
            compiled = os.path.join(args.checkdir, rel)
            if name.endswith(".o") and (replaced or os.path.exists(compiled)):
                listed.append(target if replaced else os.path.abspath(compiled))
    if replace:
        sys.exit(f"gamelink.py: not in {objdir}: {', '.join(replace)}")

    with open(args.link) as f:
        script = f.read()
    ndk = os.environ.get("ANDROID_NDK_HOME")
    if not ndk:
        sys.exit("gamelink.py: ANDROID_NDK_HOME isn't set (run in the devenv shell)")
    libcxx = os.path.join(ndk, "sources/cxx-stl/llvm-libc++/libs", args.abi)
    with open(args.wrapflags) as f:
        wraps = [line.strip()[len("-Wl,"):] for line in f if line.strip().startswith("-Wl,--wrap=")]
    toolkit = [os.path.abspath(o) for o in args.objects]
    extra = " ".join(toolkit + wraps + ["--exclude-libs", "libc++_static.a", "--exclude-libs", "libc++abi.a",
                                        os.path.join(libcxx, "libc++_static.a"), os.path.join(libcxx, "libc++abi.a")])
    # before the first library path: the objects in the order the original's are, then the toolkit's
    at = script.find(" -L")
    if at < 0:
        sys.exit(f"gamelink.py: no -L in {args.link}")
    script = script[:at] + " " + extra + script[at:]
    path = os.path.join(args.out_dir, "link.sh")
    with open(path, "w") as f:
        f.write(script)
    os.chmod(path, 0o755)
    with open(os.path.join(args.out_dir, "objects.txt"), "w") as f:
        f.write("".join(o + "\n" for o in listed + toolkit))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
