#!/usr/bin/env python3
"""Copy only safe PR source inputs into the trusted CI checkout."""
import json
import os
import re
import shutil
import stat
import sys
import urllib.error
import urllib.request
from pathlib import Path


SAFE_NAME = re.compile(r"^[A-Za-z0-9_. /-]+$")
SAFE_MODES = {"100644", "100755"}
ARM64_LIST = "config/nonmatching-arm64.csv"  # optional: a branch from before it keeps main's


def fail(message):
    print(f"::error::{message}", file=sys.stderr)
    raise SystemExit(1)


def main():
    if len(sys.argv) != 3:
        fail("usage: ci-pr-files.py PR_CHECKOUT HEAD_SHA")
    checkout = Path(sys.argv[1]).resolve()
    sha = sys.argv[2]
    if not re.fullmatch(r"[0-9a-f]{40}", sha):
        fail(f"not a commit id: {sha}")
    repo = os.environ.get("GITHUB_REPOSITORY", "")
    token = os.environ.get("GH_TOKEN", "")
    api = os.environ.get("GITHUB_API_URL", "https://api.github.com")
    if not re.fullmatch(r"[^/]+/[^/]+", repo) or not token:
        fail("GitHub repository or API token is missing")

    request = urllib.request.Request(
        f"{api}/repos/{repo}/git/trees/{sha}?recursive=1",
        headers={"Authorization": f"Bearer {token}",
                 "Accept": "application/vnd.github+json",
                 "X-GitHub-Api-Version": "2022-11-28"},
    )
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            tree = json.load(response)
    except (urllib.error.URLError, TimeoutError, json.JSONDecodeError) as error:
        fail(f"could not validate pull request tree via GitHub API: {error}")
    if tree.get("truncated"):
        fail("GitHub returned a truncated pull request tree")

    selected = []
    has_wip = False
    top_level = {}
    for entry in tree.get("tree", []):
        path, kind, mode = entry.get("path", ""), entry.get("type", ""), entry.get("mode", "")
        if path in {"src", "wip", "config"}:
            top_level[path] = (kind, mode)
        if path == "wip" or path.startswith("wip/"):
            has_wip = True
        if path in {"src", "wip", "config"} and kind != "tree":
            fail(f"PR source has an unsupported top-level entry: {path!r} ({mode} {kind})")
        if not (path.startswith("src/") or path.startswith("wip/") or path in ("config/nonmatching.csv", ARM64_LIST)):
            continue
        if kind == "tree":
            continue
        if kind != "blob" or mode not in SAFE_MODES or not SAFE_NAME.fullmatch(path):
            fail(f"PR source has an unsupported entry: {path!r} ({mode} {kind})")
        selected.append(path)

    if any(entry.get("path") == ".gitmodules" for entry in tree.get("tree", [])):
        fail("PR source contains .gitmodules")
    if top_level.get("src", (None,))[0] != "tree" or top_level.get("config", (None,))[0] != "tree":
        fail("PR tree is missing src/ or config/")
    if not (checkout / "src").is_dir() or (checkout / "src").is_symlink():
        fail("PR checkout is missing a real src/ directory")
    if not (checkout / "config").is_dir() or (checkout / "config").is_symlink():
        fail("PR checkout is missing a real config/ directory")
    if not (checkout / "config/nonmatching.csv").is_file():
        fail("PR checkout is missing src/ or config/nonmatching.csv")
    if has_wip and (checkout / "wip").is_symlink():
        fail("PR checkout contains a symlink wip/ directory")
    if not has_wip and (checkout / "wip").exists():
        fail("PR checkout has an unexpected wip/ directory")

    actual = set()
    for top in ("src", "wip"):
        root = checkout / top
        if not root.exists():
            continue
        for current, directories, files in os.walk(root, followlinks=False):
            for name in directories:
                directory = Path(current) / name
                if directory.is_symlink():
                    fail(f"PR checkout contains a symlink directory: {directory.relative_to(checkout)}")
            for name in files:
                actual.add((Path(current) / name).relative_to(checkout).as_posix())
    actual.add("config/nonmatching.csv")
    if (checkout / ARM64_LIST).exists() or (checkout / ARM64_LIST).is_symlink():
        actual.add(ARM64_LIST)
    if actual != set(selected):
        fail("PR checkout contents do not match the validated GitHub commit tree")

    for path in selected:
        source = checkout / path
        try:
            metadata = source.lstat()
        except FileNotFoundError:
            fail(f"PR checkout is missing tree entry: {path}")
        if not stat.S_ISREG(metadata.st_mode):
            fail(f"PR checkout contains a symlink or special file: {path}")

    for name in ("src", "wip", "config/nonmatching.csv"):
        target = Path(name)
        if target.is_dir() and not target.is_symlink():
            shutil.rmtree(target)
        elif target.exists() or target.is_symlink():
            target.unlink()
    shutil.copytree(checkout / "src", "src", symlinks=False)
    if has_wip:
        shutil.copytree(checkout / "wip", "wip", symlinks=False)
    Path("config").mkdir(exist_ok=True)
    shutil.copyfile(checkout / "config/nonmatching.csv", "config/nonmatching.csv")
    if ARM64_LIST in selected:
        shutil.copyfile(checkout / ARM64_LIST, ARM64_LIST)
    print(f"copied {len(selected)} validated PR entries from {sha}")


if __name__ == "__main__":
    main()
