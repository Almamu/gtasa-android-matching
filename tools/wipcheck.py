#!/usr/bin/env python3
"""Check that a change didn't cost other wip/ drafts any matching functions.

    python tools/wipcheck.py BASE.csv NEW.csv --base-tree DIR [--new-tree .] [--units config/units.csv]

`make report` writes build/wip-matching.csv: the functions of each wip/ draft that match the original
(tools/funcdiff.py --matching; docs/progress-tracking.md). A header change made for one unit can silently cost
another draft its matches. This compares a base list (main's) with the new one (the change's), per object:

- **regression**: a function lost from a draft that's byte-identical in both trees. The change didn't touch that
  draft, so something it did change (a header, config) cost the match. These fail the check.
- **changed draft**: the draft itself differs (or is new, or gone): its losses are listed as a warning; that's the
  author's own trade-off, visible in the review.
- a draft whose unit now builds from src/ in the new tree is skipped: `make`'s compare covers it.

`--base-tree` is the tree BASE.csv was built from (its wip/ and src/ are read), `--new-tree` the change's.
tools/verify-pr.sh runs this; locally, against the tree tools/post-reports.sh keeps at main:
`tools/wipcheck.py ../gtasa-report/build/wip-matching.csv build/wip-matching.csv --base-tree ../gtasa-report`.
A branch behind main can show losses it didn't cause (main's headers moved on): rebase and check again.
"""
import argparse
import collections
import csv
import os
import sys


def load(path):
    out = collections.defaultdict(set)
    with open(path) as f:
        for r in csv.DictReader(f):
            out[r["object"]].add(r["function"])
    return out


def read(path):
    try:
        with open(path, "rb") as f:
            return f.read()
    except OSError:
        return None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("base")
    ap.add_argument("new")
    ap.add_argument("--base-tree", required=True, help="the tree BASE.csv was built from")
    ap.add_argument("--new-tree", default=".", help="the tree NEW.csv was built from")
    ap.add_argument("--units", default="config/units.csv")
    ap.add_argument("-q", "--quiet", action="store_true", help="only regressions and the summary")
    args = ap.parse_args()

    with open(args.units) as f:
        source = {u["object"]: u["source"] for u in csv.DictReader(f)}
    base, new = load(args.base), load(args.new)
    regressions, changed, gained, moved = [], [], 0, []
    for obj in sorted(set(base) | set(new)):
        src = source.get(obj, "")
        lost = sorted(base[obj] - new[obj])
        gained += len(new[obj] - base[obj])
        if not lost:
            continue
        if src and os.path.isfile(os.path.join(args.new_tree, "src", src)):
            moved.append(obj)
            continue
        same = src and read(os.path.join(args.base_tree, "wip", src)) is not None and \
            read(os.path.join(args.base_tree, "wip", src)) == read(os.path.join(args.new_tree, "wip", src))
        (regressions if same else changed).append((obj, src, lost))

    for title, rows in (("REGRESSION (draft unchanged, matches lost)", regressions),
                        ("changed draft, matches lost", changed)):
        if args.quiet and rows is changed:
            continue
        for obj, src, lost in rows:
            print(f"{title}: wip/{src or obj}: {len(lost)} lost")
            for name in lost:
                print(f"    {name}")
    if moved and not args.quiet:
        print(f"moved to src/ (checked by make): {', '.join(moved)}")
    total = sum(len(v) for v in new.values())
    print(f"wip drafts: {total} matching functions ({gained} gained); {len(regressions)} draft(s) with regressions, "
          f"{len(changed)} changed draft(s) with losses")
    return 1 if regressions else 0


if __name__ == "__main__":
    sys.exit(main())
