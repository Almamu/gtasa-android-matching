#!/usr/bin/env bash
# Replace src/, wip/ and config/nonmatching.csv with a pull request's, as data, for CI's trusted half
# (.github/workflows/verify.yml): it compiles and links them with main's Makefile and tools and checks their format
# with main's .clang-format, so nothing the pull request changes elsewhere runs there (docs/workflow.md#ci).
#
#   tools/ci-pr-files.sh HEAD_SHA
#
# Refuses symlinks, submodules and file names outside a plain set of characters: names end up in make rules and
# shell recipes, and a symlink could point a compile at a file outside the tree.
set -euo pipefail
cd "$(dirname "$0")/.."

sha=$1
[[ $sha =~ ^[0-9a-f]{40}$ ]] || { echo "::error::not a commit id: $sha"; exit 1; }
# CI's checkout is shallow and has only main: fetch the commit. tools/verify-pr.sh fetches it beforehand, in a
# worktree of a full clone, where --depth would make the shared repository shallow
git cat-file -e "$sha^{commit}" 2>/dev/null || git fetch --no-tags --depth=1 origin "$sha"

paths=(src config/nonmatching.csv)
if git cat-file -e "$sha":wip 2>/dev/null; then paths+=(wip); fi
bad=$(git ls-tree -r --full-tree "$sha" -- "${paths[@]}" |
  awk -F'\t' '$1 !~ /^100(644|755) blob / || $2 !~ /^[A-Za-z0-9_.\/ -]+$/ { print $2 }')
if [[ -n $bad ]]; then
  echo "::error::the pull request has files CI won't build (symlinks, submodules or unusual names): $bad"
  exit 1
fi

rm -rf src wip
git checkout "$sha" -- "${paths[@]}"
echo "${paths[*]} from $sha: $(find src -type f | wc -l) files in src/"
