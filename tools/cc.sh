#!/usr/bin/env bash
# Compile one file for armv7 with the original game's flags (docs/toolchain.md#compile-flags), with the original's
# compiler: the Windows NDK r15c clang.exe, under wine (docs/toolchain.md#the-windows-host).
#
#   tools/cc.sh [--arch armv7|arm64] [--lib] [--c|--c++|--ir] <source> <output.o> [extra flags...]
#
# --arch  the target: armv7 (the default, lib/armeabi-v7a) or arm64 (lib/arm64-v8a; docs/toolchain.md#arm64-flags).
#         GTASA_ARCH=arm64 does the same
# --lib   third-party library flags (no -ffinite-math-only)
# --c     compile as C (default: by extension, .c is C, everything else C++)
# --c++   compile as C++ (libjpeg's .C files were compiled as C++)
# --ir    compile LLVM IR (a .ll from -S -emit-llvm) with the same target and code generation flags; add
#         -Xclang -disable-llvm-passes for code generation only (docs/decompiling.md#5-working-from-the-ir)
#
# GTASA_CLANG=linux compiles with the Linux NDK's ndk-clang/ndk-clang++ instead: about twice as fast, no wine, and the
# same code except where the host's unstable sorts decide it (a few functions; docs/toolchain.md#the-windows-host).
set -euo pipefail

lib=0 lang= arch=${GTASA_ARCH:-armv7}
while [[ $# -gt 0 && $1 == --* ]]; do
  case $1 in
    --arch) arch=$2; shift ;;
    --lib) lib=1 ;;
    --c) lang=c ;;
    --c++) lang=c++ ;;
    --ir) lang=ir ;;
    *) echo "unknown option $1" >&2; exit 2 ;;
  esac
  shift
done
src=$1 out=$2; shift 2
[[ -z $lang ]] && { [[ $src == *.c ]] && lang=c || lang=c++; }

case $arch in
  armv7)
    flags=(
      -target armv7-none-linux-androideabi
      -gcc-toolchain "$ANDROID_NDK_HOME/toolchains/arm-linux-androideabi-4.9/prebuilt/linux-x86_64"
      --sysroot="$ANDROID_NDK_HOME/sysroot"
      -isystem "$ANDROID_NDK_HOME/sysroot/usr/include/arm-linux-androideabi"
      -D__ANDROID_API__=24
      -march=armv7-a -mthumb -mfpu=neon -mfloat-abi=softfp
      -O2 -g -fpic -fno-strict-aliasing -fstack-protector -funwind-tables -fno-math-errno
    ) ;;
  arm64)
    # docs/toolchain.md#arm64-flags: armv7's flags but for the target, plus -ffp-contract=fast (fused fmadd/fmsub)
    flags=(
      -target aarch64-none-linux-android
      -gcc-toolchain "$ANDROID_NDK_HOME/toolchains/aarch64-linux-android-4.9/prebuilt/linux-x86_64"
      --sysroot="$ANDROID_NDK_HOME/sysroot"
      -isystem "$ANDROID_NDK_HOME/sysroot/usr/include/aarch64-linux-android"
      -D__ANDROID_API__=24
      -O2 -g -fpic -fno-strict-aliasing -fstack-protector -funwind-tables -fno-math-errno -ffp-contract=fast
    ) ;;
  *) echo "tools/cc.sh: --arch is armv7 or arm64" >&2; exit 2 ;;
esac
if [[ $lang == c++ ]]; then
  compiler=ndk-clang++
  # libc++ (docs/toolchain.md), as ndk-build adds it for APP_STL := c++_static: its <math.h> has the float overloads
  # the game calls (acos(float) inlines to acosf)
  flags+=(-x c++ -std=gnu++14 -fno-exceptions -fno-rtti
    -isystem "$ANDROID_NDK_HOME/sources/cxx-stl/llvm-libc++/include"
    -isystem "$ANDROID_NDK_HOME/sources/android/support/include"
    -isystem "$ANDROID_NDK_HOME/sources/cxx-stl/llvm-libc++abi/include")
elif [[ $lang == ir ]]; then
  compiler=ndk-clang
  flags+=(-x ir -Wno-unused-command-line-argument)
else
  compiler=ndk-clang
fi
[[ $lib == 0 ]] && flags+=(-ffinite-math-only)

mkdir -p "$(dirname "$out")"
case ${GTASA_CLANG:-windows} in
  linux) exec "$compiler" "${flags[@]}" -c "$src" -o "$out" "$@" ;;
  windows) ;;
  *) echo "tools/cc.sh: GTASA_CLANG is windows (the default) or linux" >&2; exit 2 ;;
esac

# The Windows build of the same clang: the Linux one gives the same code but where LLVM's result depends on the order
# in which the host's unstable sorts leave equal elements (msvcrt's qsort, libstdc++'s std::sort). Committed under
# thirdparty/ndk-r15c-windows (docs/third-party.md#vendored-copies) with its DLL and builtin headers, in the NDK's
# layout, so it finds them itself (as its -resource-dir); the rest of the NDK (sysroot, libc++) is the Linux one's, the
# same files, through wine's Z: drive. clang.exe compiles C++ too: the language comes from -x.
repo=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
clang=$repo/thirdparty/ndk-r15c-windows/llvm/bin/clang.exe
[[ -f $clang ]] || { echo "tools/cc.sh: no $clang: it's committed; is the checkout complete?" >&2; exit 2; }
command -v wine >/dev/null || { echo "tools/cc.sh: wine isn't on PATH: run it in the devenv shell" >&2; exit 2; }

# The build's own wine prefix, made by the first compile (quietly: no Mono or Gecko, no window), the others wait
export WINEPREFIX=$repo/build/wine WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml=' DISPLAY=
if [[ ! -f $WINEPREFIX/.ready ]]; then
  flock "$repo/build/wine.lock" bash -c '[[ -f $WINEPREFIX/.ready ]] || { rm -rf "$WINEPREFIX" &&
    wineboot -i >/dev/null 2>&1 && wineserver -w && touch "$WINEPREFIX/.ready"; }'
fi

# clang.exe can't write a file whose path (plus its temporary file's suffix) is longer than Windows' MAX_PATH, 260
# characters ("unable to open output file ...: 'Invalid argument'"): the object and the dependency file go to a short
# temporary directory first. Paths in the dependency file are made Unix paths, should clang.exe write any Windows ones
tmp=$(mktemp -d "${TMPDIR:-/tmp}/cc.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
args=() depfile=
while [[ $# -gt 0 ]]; do
  case $1 in
    -MF) depfile=$2; args+=(-MF "$tmp/d"); shift ;;
    *) args+=("$1") ;;
  esac
  shift
done
wine "$clang" "${flags[@]}" -c "$src" -o "$tmp/o" "${args[@]}"
if [[ -n $depfile ]]; then
  sed -E 's#(^|[[:space:]])[A-Za-z]:\\#\1/#g; s#\\([^[:space:]])#/\1#g' "$tmp/d" > "$depfile"
fi
mv "$tmp/o" "$out"
