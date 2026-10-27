#!/usr/bin/env python3
"""List the claimed chunk issues with their last activity, and flag the stale claims.

    python tools/claims.py [--stale-days 7] [--stale]

A claim is a comment containing "Claimed" (or "claiming") on an open issue whose title starts with "Decompile"; a
later "Released" comment ends it (docs/workflow.md#claims). An issue's last activity is the latest of its comments
and of the pull requests titled `#N: ...` (or, before 2026-10-20, ending in `(#N)`), opened, updated or merged. A
claim is stale when there's been no activity for more than --stale-days and no such pull request is open: anyone
may then ask on the issue and, after 2 days without an answer, take the chunk. `--stale` lists only those. It only
reads, with gh (-R Almamu/gtasa-android-matching).
"""
import argparse
import datetime
import json
import re
import subprocess
import sys

REPO = "Almamu/gtasa-android-matching"
CLAIM = re.compile(r"\bclaim(ed|ing)\b", re.I)
RELEASE = re.compile(r"\breleas(ed|ing)\b", re.I)


def gh(*args):
    r = subprocess.run(["gh", *args, "-R", REPO], capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"gh {' '.join(args)}: {r.stderr.strip()}")
    return json.loads(r.stdout)


def when(s):
    return datetime.datetime.fromisoformat(s.replace("Z", "+00:00")) if s else None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--stale-days", type=int, default=7, help="days without activity before a claim is stale")
    ap.add_argument("--stale", action="store_true", help="only the stale claims")
    args = ap.parse_args()

    issues = gh("issue", "list", "--state", "open", "--search", "Decompile in:title", "-L", "1000",
                "--json", "number,title,comments")
    prs = gh("pr", "list", "--state", "all", "-L", "2000", "--json", "number,title,state,updatedAt,mergedAt")
    by_issue = {}
    for p in prs:
        # "#N: ..." since 2026-10-20; earlier pull requests ended their title with "(#N)"
        m = re.match(r"#(\d+):", p["title"]) or re.search(r"\(#(\d+)\)\s*$", p["title"])
        if m:
            by_issue.setdefault(int(m.group(1)), []).append(p)

    now = datetime.datetime.now(datetime.timezone.utc)
    rows = []
    for i in issues:
        if not i["title"].startswith("Decompile"):
            continue
        claimant, claimed_at = None, None
        for c in i["comments"]:  # in order: the last claim or release wins
            if RELEASE.search(c["body"]):
                claimant, claimed_at = None, None
            elif CLAIM.search(c["body"]):
                claimant, claimed_at = (c.get("author") or {}).get("login", "?"), c["createdAt"]
        if not claimant:
            continue
        times = [when(c["createdAt"]) for c in i["comments"]]
        open_prs = []
        for p in by_issue.get(i["number"], []):
            times.append(when(p["mergedAt"]) or when(p["updatedAt"]))
            if p["state"] == "OPEN":
                open_prs.append(p["number"])
        last = max(t for t in times if t)
        days = (now - last).days
        stale = days > args.stale_days and not open_prs
        rows.append((i["number"], claimant, last, days, open_prs, stale, i["title"][len("Decompile "):]))

    rows.sort(key=lambda r: (not r[5], -r[3]))
    shown = [r for r in rows if r[5] or not args.stale]
    print(f"{'issue':>6}  {'claimant':<14} {'last activity':<11} {'days':>4}  {'open PRs':<10} {'':5}  chunk")
    for n, who, last, days, open_prs, stale, title in shown:
        prs_s = ",".join(f"#{p}" for p in open_prs) or "-"
        print(f"{'#' + str(n):>6}  {who:<14} {last:%Y-%m-%d}  {days:>4}  {prs_s:<10} {'STALE' if stale else '':5}  "
              f"{title[:60]}")
    print(f"{len(rows)} claimed chunk(s), {sum(r[5] for r in rows)} stale (no activity for more than "
          f"{args.stale_days} days and no open pull request)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
