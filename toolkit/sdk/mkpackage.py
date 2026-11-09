#!/usr/bin/env python3
"""Package a mod as a .gtamod file (specs/001-embedded-mod-toolkit/contracts/package.md): a zip of stored
(uncompressed) entries, mod.wasm at the root and the mod's data files under data/.

    mkpackage.py OUT.gtamod MOD.wasm [DATA_DIR]

The file is reproducible: entries in byte order of their names, every timestamp the zip format's earliest
(1980-01-01), no extra fields or permissions, so the same mod always gives the same bytes. Data paths must follow the
path rules (ASCII letters, digits, `_ - . /`; no empty, `.` or `..` components; no component ending in `.`; at most
128 bytes; lowercase, as the game compares them case-insensitively).
"""
import os
import re
import sys
import zipfile

PATH_RE = re.compile(r"[A-Za-z0-9_.\-/]{1,128}\Z")
EPOCH = (1980, 1, 1, 0, 0, 0)


def check_path(path):
    if not PATH_RE.match(path):
        return "only ASCII letters, digits and _ - . /, at most 128 bytes"
    for part in path.split("/"):
        if part in ("", ".", ".."):
            return "empty, . or .. component"
        if part.endswith("."):
            return "a component ends in '.'"
    if path != path.lower():
        return "upper-case letters (paths are compared case-insensitively: write them in lowercase)"
    return None


def main(argv):
    if len(argv) not in (3, 4):
        print("usage: mkpackage.py OUT.gtamod MOD.wasm [DATA_DIR]", file=sys.stderr)
        return 2
    out, wasm = argv[1], argv[2]
    entries = [("mod.wasm", wasm)]
    if len(argv) == 4:
        root = argv[3]
        for folder, dirs, files in os.walk(root):
            dirs.sort()
            for name in files:
                full = os.path.join(folder, name)
                rel = os.path.relpath(full, root).replace(os.sep, "/")
                problem = check_path("data/" + rel)
                if problem:
                    print(f"{full}: {problem}", file=sys.stderr)
                    return 1
                entries.append(("data/" + rel, full))
    entries.sort(key=lambda e: e[0].encode())
    with zipfile.ZipFile(out, "w", zipfile.ZIP_STORED) as z:
        for name, path in entries:
            info = zipfile.ZipInfo(name, EPOCH)
            info.compress_type = zipfile.ZIP_STORED
            info.create_system = 0
            info.external_attr = 0
            with open(path, "rb") as f:
                z.writestr(info, f.read())
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
