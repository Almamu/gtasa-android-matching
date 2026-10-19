#!/usr/bin/env bash
# Compile one file for armv7 with the original game's flags (docs/toolchain.md#compile-flags).
#
#   tools/cc.sh [--lib] [--c|--c++] <source> <output.o> [extra flags...]
#
# --lib   third-party library flags (no -ffinite-math-only)
# --c     compile as C (default: by extension, .c is C, everything else C++)
# --c++   compile as C++ (libjpeg's .C files were compiled as C++)
set -euo pipefail

lib=0 lang=
while [[ $# -gt 0 && $1 == --* ]]; do
  case $1 in
    --lib) lib=1 ;;
    --c) lang=c ;;
    --c++) lang=c++ ;;
    *) echo "unknown option $1" >&2; exit 2 ;;
  esac
  shift
done
src=$1 out=$2; shift 2
[[ -z $lang ]] && { [[ $src == *.c ]] && lang=c || lang=c++; }

flags=(
  -target armv7-none-linux-androideabi
  -gcc-toolchain "$ANDROID_NDK_HOME/toolchains/arm-linux-androideabi-4.9/prebuilt/linux-x86_64"
  --sysroot="$ANDROID_NDK_HOME/sysroot"
  -isystem "$ANDROID_NDK_HOME/sysroot/usr/include/arm-linux-androideabi"
  -D__ANDROID_API__=24
  -march=armv7-a -mthumb -mfpu=neon -mfloat-abi=softfp
  -O2 -g -fpic -fno-strict-aliasing -fstack-protector -funwind-tables -fno-math-errno
)
if [[ $lang == c++ ]]; then
  compiler=ndk-clang++
  # libc++ (docs/toolchain.md), as ndk-build adds it for APP_STL := c++_static: its <math.h> has the float overloads
  # the game calls (acos(float) inlines to acosf)
  flags+=(-x c++ -std=gnu++11 -fno-exceptions -fno-rtti
    -isystem "$ANDROID_NDK_HOME/sources/cxx-stl/llvm-libc++/include"
    -isystem "$ANDROID_NDK_HOME/sources/android/support/include"
    -isystem "$ANDROID_NDK_HOME/sources/cxx-stl/llvm-libc++abi/include")
else
  compiler=ndk-clang
fi
[[ $lib == 0 ]] && flags+=(-ffinite-math-only)

mkdir -p "$(dirname "$out")"
exec "$compiler" "${flags[@]}" -c "$src" -o "$out" "$@"
