#!/usr/bin/env bash
# Verify a pull request locally, the way .github/workflows/verify.yml does, with its compile in a sandbox: the
# fallback while GitHub Actions can't run, and a way to check a branch before opening a pull request
# (docs/workflow.md#ci).
#
#   tools/verify-pr.sh PR_NUMBER [-j N]       a pull request of origin
#   tools/verify-pr.sh --ref REF [-j N]       any commit (a local branch)
#
# Run it through the devenv shell (direnv exec . tools/verify-pr.sh 42). It works in a worktree of origin/main kept at
# ../gtasa-verify (VERIFY_DIR), so main's Makefile and tools do the work, and takes only src/, wip/ and the
# nonmatching lists from the pull request, as data (with the refusals CI's tools/ci-pr-files.sh applies). Then:
#
#   1. base: main's own build (trusted code), once per main commit: its build/wip-matching.csv and wip/ are kept for
#      the regression check;
#   2. format: main's tools/format.sh --check on the pull request's sources (clang-format only reads them);
#   3. compile: `make compile`, then with ARCH=arm64, inside a bubblewrap sandbox: no network, no $HOME, nothing of the original (lib/,
#      the split pieces, build/.cache) and no keys (~/.config); /nix/store and main's tree (with the compiler and
#      the third-party sources committed under thirdparty/) read-only, a fresh build
#      directory the only writable place. The compiler and the Makefile fragments (.d files) the pull request's
#      sources produce never run outside it, and the .d files are deleted before anything else reads build/;
#   4. outside the sandbox, main's tools graft, link and compare the compiled objects (data) with the original, write
#      the report, tools/wipcheck.py compares the drafts' matches with main's, and `make ARCH=arm64` does the arm64
#      build the same way.
#
# Prints one verdict line per check and exits non-zero if any failed.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/.." && pwd)
verify=${VERIFY_DIR:-$(dirname "$repo")/gtasa-verify}
jobs=$(nproc)
pr= ref=
while [[ $# -gt 0 ]]; do
  case $1 in
    --ref) ref=$2; shift ;;
    -j) jobs=$2; shift ;;
    [0-9]*) pr=$1 ;;
    *) echo "usage: tools/verify-pr.sh PR_NUMBER | --ref REF [-j N]" >&2; exit 2 ;;
  esac
  shift
done
[[ -n $pr || -n $ref ]] || { echo "usage: tools/verify-pr.sh PR_NUMBER | --ref REF [-j N]" >&2; exit 2; }
[[ -n ${ANDROID_NDK_HOME:-} ]] || { echo "run it in the devenv shell: direnv exec . tools/verify-pr.sh ..." >&2; exit 2; }
bwrap=${BWRAP:-$(command -v bwrap || true)}
[[ -n $bwrap ]] || { echo "bubblewrap (bwrap) is needed for the sandbox: it's in devenv.nix" >&2; exit 2; }
[[ -f $repo/lib/armeabi-v7a/libGTASA.so && -f $repo/lib/arm64-v8a/libGTASA.so ]] ||
  { echo "needs the originals in lib/ in $repo" >&2; exit 2; }

say() { printf '\n== %s\n' "$*"; }
git -C "$repo" fetch -q origin main
main=$(git -C "$repo" rev-parse origin/main)
if [[ -n $pr ]]; then
  git -C "$repo" fetch -q origin "+refs/pull/$pr/head:refs/verify/pr-$pr"
  sha=$(git -C "$repo" rev-parse "refs/verify/pr-$pr")
  what="pull request #$pr ($sha)"
else
  sha=$(git -C "$repo" rev-parse --verify "$ref^{commit}")
  what="$ref ($sha)"
fi

tree=$verify/tree
mkdir -p "$verify/base"
if [[ ! -d $tree ]]; then
  git -C "$repo" worktree add -q --detach "$tree" "$main"
else
  git -C "$tree" checkout -q --detach --force "$main"
  git -C "$tree" clean -q -fdx -e /build
fi
rm -f "$tree/lib"
mkdir -p "$tree/build"
# The compiler, libgcc.a and the third-party sources are main's, committed under thirdparty/ (never the pull
# request's: tools/ci-pr-files.sh only takes src/, wip/ and config/nonmatching.csv). A main from before they were
# committed read them from build/thirdparty, laid out the same: it gets this checkout's thirdparty/ there
legacy=
[[ -L $tree/build/thirdparty ]] && rm -f "$tree/build/thirdparty"
if [[ ! -f $tree/thirdparty/ndk-r15c-windows/llvm/bin/clang.exe ]]; then
  legacy=1
  ln -s "$repo/thirdparty" "$tree/build/thirdparty"
fi
[[ -d $tree/build/.cache ]] || { [[ -d $repo/build/.cache ]] && cp -a "$repo/build/.cache" "$tree/build/.cache"; } || true
# the build's own outputs, from the base or an earlier run; the split pieces and caches stay
clean_build() {
  rm -rf "$tree/build/cc" "$tree/build/obj" "$tree/build/units" "$tree/build/units.mk" "$tree/build/.sources" \
    "$tree/build/decompiled.txt" "$tree/build/wip.txt" "$tree/build/wip-matching.csv" "$tree/build/libGTASA.so" \
    "$tree/build/arm64/cc" "$tree/build/arm64/obj" "$tree/build/arm64/units" "$tree/build/arm64/units.mk" \
    "$tree/build/arm64/.sources" "$tree/build/arm64/decompiled.txt" "$tree/build/arm64/linked.txt" \
    "$tree/build/arm64/libGTASA.so"
}

# 1. main's build, for the drafts' baseline (trusted: main's own sources)
if [[ ! -f $verify/base/$main.csv ]]; then
  say "base: building main ${main:0:12} (once per main commit)"
  clean_build
  ln -s "$repo/lib" "$tree/lib"
  (cd "$tree" && make -j"$jobs" report >"$verify/base/$main.log" 2>&1) ||
    { tail -20 "$verify/base/$main.log"; echo "main itself doesn't build: see $verify/base/$main.log" >&2; exit 1; }
  rm -f "$tree/lib"
  rm -rf "$verify/base/$main-tree"
  mkdir -p "$verify/base/$main-tree"
  cp -r "$tree/wip" "$verify/base/$main-tree/" 2>/dev/null || true
  cp "$tree/build/wip-matching.csv" "$verify/base/$main.csv"
fi

# take the pull request's files as data, from the local clone (CI's tools/ci-pr-files.sh checks a separate checkout
# against the GitHub API's tree instead, and needs a token), with the same refusals: symlinks, submodules and file
# names outside a plain set of characters (names end up in make rules and shell recipes)
say "taking src/, wip/ and the nonmatching lists from $what"
paths=(src config/nonmatching.csv)
git -C "$tree" cat-file -e "$sha":wip 2>/dev/null && paths+=(wip)
git -C "$tree" cat-file -e "$sha":config/nonmatching-arm64.csv 2>/dev/null && paths+=(config/nonmatching-arm64.csv)
bad=$(git -C "$tree" ls-tree -r --full-tree "$sha" -- "${paths[@]}" |
  awk -F'\t' '$1 !~ /^100(644|755) blob / || $2 !~ /^[A-Za-z0-9_.\/ -]+$/ { print $2 }')
[[ -z $bad ]] || { echo "the pull request has files CI won't build (symlinks, submodules or unusual names): $bad" >&2; exit 1; }
rm -rf "$tree/src" "$tree/wip"
git -C "$tree" checkout "$sha" -- "${paths[@]}"

# 2. format
format=ok
(cd "$tree" && tools/format.sh --check >"$verify/format.txt" 2>&1) || format=failed

# 3. compile, sandboxed
say "compiling in the sandbox"
clean_build
# a draft's relative includes resolve through its unit's src/ directory (tools/configure.py makes it; src/ is
# read-only in the sandbox). Paths come from git, which has no '..' components
(cd "$tree" && { find wip -type f 2>/dev/null || true; } | sed -n 's#^wip/\(.*\)/[^/]*$#src/\1#p' | sort -u |
  while read -r d; do mkdir -p "$d"; done)
stage=$verify/stage
rm -rf "$stage"
mkdir -p "$stage"
legacy_bind=()
if [[ -n $legacy ]]; then
  mkdir -p "$stage/thirdparty"
  legacy_bind=(--ro-bind "$repo/thirdparty" "$tree/build/thirdparty")
fi
path=$(tr ':' '\n' <<<"$PATH" | grep '^/nix/store/' | paste -sd: -)
compile=ok
"$bwrap" --unshare-all --die-with-parent --new-session \
  --tmpfs /tmp \
  --ro-bind /nix/store /nix/store \
  --ro-bind "$tree" "$tree" \
  --bind "$stage" "$tree/build" \
  "${legacy_bind[@]}" \
  --proc /proc --dev /dev \
  --symlink "$(readlink -f "$(command -v bash)")" /bin/sh \
  --symlink "$(readlink -f "$(command -v env)")" /usr/bin/env \
  --clearenv --setenv PATH "$path" --setenv HOME /tmp --setenv TMPDIR /tmp --setenv LC_ALL C \
  --setenv ANDROID_NDK_HOME "$ANDROID_NDK_HOME" \
  --chdir "$tree" \
  sh -c 'make -j"$1" compile && make -j"$1" compile ARCH=arm64' sh "$jobs" >"$verify/compile.log" 2>&1 || compile=failed
# Makefile fragments written from the pull request's sources: never read outside the sandbox
find "$stage" -name '*.d' -delete
[[ -z $legacy ]] || rmdir "$stage/thirdparty"
for f in cc units units.mk .sources decompiled.txt wip.txt; do
  [[ -e $stage/$f ]] && mv "$stage/$f" "$tree/build/$f"
done
mkdir -p "$tree/build/arm64"
for f in cc units units.mk .sources decompiled.txt; do
  [[ -e $stage/arm64/$f ]] && mv "$stage/arm64/$f" "$tree/build/arm64/$f"
done

# 4. link, compare, report and check the drafts, with main's tools on the compiled objects
match=failed regressions=failed arm64=failed
if [[ $compile == ok ]]; then
  say "linking and comparing"
  ln -s "$repo/lib" "$tree/lib"
  if (cd "$tree" && make -q compile) && (cd "$tree" && make -j"$jobs" report >"$verify/report.log" 2>&1); then
    match=ok
    (cd "$tree" && python -B "$here/wipcheck.py" "$verify/base/$main.csv" build/wip-matching.csv \
      --base-tree "$verify/base/$main-tree" >"$verify/wipcheck.txt" 2>&1) && regressions=ok
  fi
  say "linking and comparing arm64"
  (cd "$tree" && make -q compile ARCH=arm64 && make -j"$jobs" ARCH=arm64 >"$verify/arm64.log" 2>&1) && arm64=ok
  rm -f "$tree/lib"
fi

say "$what against main ${main:0:12}"
printf '  %-12s %s\n' compile "$compile$([[ $compile == ok ]] || echo " (see $verify/compile.log)")"
printf '  %-12s %s\n' match "$match$([[ $match == ok ]] && echo ": byte-identical to the original" ||
  echo " (see $verify/report.log)")"
printf '  %-12s %s\n' arm64 "$arm64$([[ $arm64 == ok ]] && echo ": byte-identical to the original" ||
  echo " (see $verify/arm64.log)")"
printf '  %-12s %s\n' format "$format$([[ $format == ok ]] || echo ": run tools/format.sh on $(paste -sd' ' "$verify/format.txt")")"
printf '  %-12s %s\n' regressions "$regressions$([[ -f $verify/wipcheck.txt ]] && echo ": $(tail -1 "$verify/wipcheck.txt")")"
[[ $regressions == ok || ! -f $verify/wipcheck.txt ]] || grep -v '^wip drafts:' "$verify/wipcheck.txt" | sed 's/^/    /'
[[ $match == ok ]] && grep -E '^(total|Game|RenderWare|Platform)' "$verify/report.log" | sed 's/^/    /'
[[ $compile == ok && $match == ok && $arm64 == ok && $format == ok && $regressions == ok ]]
