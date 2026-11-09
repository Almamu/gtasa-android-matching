#!/usr/bin/env bash
# Build mods: one module per mod, the same file for every game build, packaged as a .gtamod
# (specs/001-embedded-mod-toolkit/contracts/package.md). Run it in the SDK's shell:
#
#   nix-shell toolkit/sdk/shell.nix --run toolkit/sdk/build-mods.sh
#       every mod under toolkit/sdk/examples/ and toolkit/sdk/tests/ into build/mods/{examples,tests}/, and each test
#       set (toolkit/sdk/tests/sets/<set>/, mods with their own order.cfg) into build/mods/sets/<set>/
#   toolkit/sdk/build-mods.sh --mod DIR [--out OUTDIR]
#       one mod, anywhere (default OUTDIR: the current directory)
#   --wasm  write a bare <name>.wasm instead of <name>.gtamod (a mod without data/)
#
# A mod is a directory: mod.toml (the manifest, toolkit/sdk/mkmanifest.py), its *.c and *.cpp sources, optionally
# data/ (packaged under data/), cflags (extra compiler flags, for test mods), expect (a test mod's expected result,
# toolkit/sdk/tests/README.md: copied next to the package as <name>.expect) and raw/ (test files copied as they are,
# e.g. a file that isn't a module; no mod.toml needed).
set -euo pipefail

sdk=$(cd "$(dirname "$(realpath "$0")")" && pwd)
root=$(cd "$sdk/../.." && pwd)
cc=${WASM_CC:-clang}

# The pinned WebAssembly features (research R11): clang 21's default set, written out so another clang version can't
# change what mods use. The game refuses modules with anything else.
features=(-mcpu=mvp -mmutable-globals -msign-ext -mnontrapping-fptoint -mbulk-memory -mmultivalue -mreference-types)
# wasm32 without libc: the game's imports are the only way out of the sandbox. Exports come from GTA_EXPORT
# (export_name) on the definitions, so only the callbacks a mod defines are exported, not its helpers.
cflags=(--target=wasm32 -O2 -nostdlib -ffreestanding "${features[@]}" -I "$sdk")
cxxflags=(-std=c++17 -fno-exceptions -fno-rtti)
ldflags=(-Wl,--no-entry -Wl,--strip-all)

wasm=0 one= out=
while (($#)); do
  case $1 in
    --wasm) wasm=1 ;;
    --mod) one=$2; shift ;;
    --out) out=$2; shift ;;
    *) echo "usage: build-mods.sh [--wasm] [--mod DIR [--out OUTDIR]]" >&2; exit 2 ;;
  esac
  shift
done

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# the game classes' declarations (gta_classes.h, gta_mod.hpp) from toolkit/api/classes.csv, so they're never stale
if [[ -f $root/toolkit/api/classes.csv ]]; then
  python3 "$root/toolkit/gen/genclasses.py" --csv "$root/toolkit/api/classes.csv" --out "$tmp/gen" --sdk "$sdk"
fi

# build_mod DIR OUTDIR: one mod directory into OUTDIR
build_mod() {
  local dir=$1 dst=$2 name
  name=$(basename "$dir")
  mkdir -p "$dst"
  if [[ -d $dir/raw ]]; then
    cp "$dir"/raw/* "$dst/"
  fi
  # expect, and expect2... for the runs after the first (toolkit/sdk/tests/README.md)
  for e in "$dir"/expect*; do
    [[ -f $e ]] && cp "$e" "$dst/$name.$(basename "$e")"
  done
  [[ -f $dir/mod.toml ]] || return 0

  local srcs=() objs=() extra=()
  mapfile -t srcs < <(find "$dir" -maxdepth 1 -type f \( -name '*.c' -o -name '*.cpp' \) | sort)
  ((${#srcs[@]})) || { echo "$dir: no sources" >&2; return 1; }
  [[ -f $dir/cflags ]] && read -ra extra <"$dir/cflags"
  local work=$tmp/$name
  mkdir -p "$work"
  for src in "${srcs[@]}"; do
    local obj=$work/$(basename "$src").o
    if [[ $src == *.cpp ]]; then
      "$cc" "${cflags[@]}" "${cxxflags[@]}" "${extra[@]}" -c "$src" -o "$obj"
    else
      "$cc" "${cflags[@]}" -std=c11 "${extra[@]}" -c "$src" -o "$obj"
    fi
    objs+=("$obj")
  done
  "$cc" "${cflags[@]}" "${extra[@]}" "${ldflags[@]}" "${objs[@]}" -o "$work/code.wasm"
  python3 "$sdk/mkmanifest.py" "$dir/mod.toml" "$work/code.wasm" "$work/mod.wasm"

  if ((wasm)); then
    [[ -d $dir/data ]] && { echo "$dir: has data/, which a bare .wasm can't carry" >&2; return 1; }
    cp "$work/mod.wasm" "$dst/$name.wasm"
    echo "built $dst/$name.wasm ($(wc -c <"$dst/$name.wasm") bytes)"
  else
    local data=()
    [[ -d $dir/data ]] && data=("$dir/data")
    python3 "$sdk/mkpackage.py" "$dst/$name.gtamod" "$work/mod.wasm" "${data[@]}"
    echo "built $dst/$name.gtamod ($(wc -c <"$dst/$name.gtamod") bytes)"
  fi
}

if [[ -n $one ]]; then
  build_mod "$(cd "$one" && pwd)" "${out:-$PWD}"
  exit 0
fi

out=${out:-$root/build/mods}
rm -rf "$out"
for group in examples tests; do
  for dir in "$sdk/$group"/*/; do
    dir=${dir%/}
    [[ $(basename "$dir") == sets ]] && continue
    [[ -f $dir/mod.toml || -d $dir/raw ]] || continue
    build_mod "$dir" "$out/$group"
  done
done
for set in "$sdk"/tests/sets/*/; do
  [[ -d $set ]] || continue
  set=${set%/}
  for dir in "$set"/*/; do
    build_mod "${dir%/}" "$out/sets/$(basename "$set")"
  done
  for cfg in order.cfg permissions.cfg; do
    [[ -f $set/$cfg ]] && cp "$set/$cfg" "$out/sets/$(basename "$set")/"
  done
done
