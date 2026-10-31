#!/usr/bin/env bash
# Build an assertions-enabled clang from the exact sources of NDK r15c's compiler (docs/toolchain.md#the-compilers-
# source), so `-mllvm -debug-only=<pass>` traces (regalloc, isel, jump-threading, machine-sink...) work:
# tools/cc-debug.sh compiles with it. Its code matches clang.exe's on every unit (docs/toolchain.md#a-debug-build-of-
# the-compiler).
#
#   tools/build-debug-clang.sh LLVM_CLONE CLANG_CLONE
#
# LLVM_CLONE and CLANG_CLONE are clones of https://android.googlesource.com/platform/external/llvm and .../clang
# (any checkout: the pinned commits are exported with `git archive`, the clones aren't touched). Writes the sources to
# build/clang-r15c-src and the build to build/clang-r15c-build (~5 minutes at -j16; JOBS=N to change). Run it in the
# dev shell (cmake, ninja, gcc).
set -euo pipefail

LLVM_COMMIT=40629e6d4dbbaa22cf42174790b45a8075ed3971
CLANG_COMMIT=d3aef9bb1abef05fe425b86e8023214d39fe6acd

[[ $# == 2 ]] || { sed -n '2,12p' "$0" >&2; exit 2; }
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
src=$root/build/clang-r15c-src out=$root/build/clang-r15c-build

if [[ ! -f $src/llvm/CMakeLists.txt ]]; then
  mkdir -p "$src/llvm" "$src/clang"
  git -C "$1" archive "$LLVM_COMMIT" | tar -x -C "$src/llvm"
  git -C "$2" archive "$CLANG_COMMIT" | tar -x -C "$src/clang"
  # the only source edit: CMake 4 refuses OLD for this policy (build system only: whether a target's SOURCES list
  # $<TARGET_OBJECTS:...> expressions)
  sed -i 's/cmake_policy(SET CMP0051 OLD)/cmake_policy(SET CMP0051 NEW)/' "$src/llvm/CMakeLists.txt"
fi

mkdir -p "$out"
cd "$out"
# libstdc++ like clang.exe's mingw build; the -include/-fno-* flags let 2017's sources build with today's GCC.
# The version settings reproduce the NDK's `Android clang version 5.0.300080` string; Android's own
# clang/include/clang/Config/config.h (in the sources) configures the rest as Android's build did.
cmake -G Ninja "$src/llvm" \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS_RELEASE=-O2 -DCMAKE_CXX_FLAGS_RELEASE=-O2 \
  -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
  -DCMAKE_CXX_FLAGS="-include cstdint -include limits -include string -fno-strict-aliasing -fno-delete-null-pointer-checks -fno-lifetime-dse -w" \
  -DLLVM_ENABLE_ASSERTIONS=ON -DLLVM_TARGETS_TO_BUILD=ARM \
  -DLLVM_EXTERNAL_CLANG_SOURCE_DIR="$src/clang" -DLLVM_ENABLE_PROJECTS= \
  -DLLVM_DEFAULT_TARGET_TRIPLE=x86_64-unknown-linux \
  -DLLVM_VERSION_PATCH=300080 -DLLVM_VERSION_SUFFIX= -DCLANG_VENDOR=Android -DLLVM_APPEND_VC_REV=OFF \
  -DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF -DLLVM_INCLUDE_DOCS=OFF -DLLVM_INCLUDE_UTILS=OFF \
  -DLLVM_BUILD_TESTS=OFF -DCLANG_INCLUDE_TESTS=OFF -DCLANG_INCLUDE_DOCS=OFF \
  -DCLANG_ENABLE_ARCMT=OFF -DCLANG_ENABLE_STATIC_ANALYZER=OFF \
  -DLLVM_ENABLE_TERMINFO=OFF -DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_LIBEDIT=OFF \
  -DLLVM_ENABLE_OCAMLDOC=OFF -DLLVM_ENABLE_BINDINGS=OFF \
  -DPYTHON_EXECUTABLE="$(command -v python3)" >/dev/null
ninja -j "${JOBS:-16}" clang
# Android's config.h has CLANG_LIBDIR_SUFFIX "64": the driver looks for its builtin headers under lib64/
ln -sfn lib lib64
# an MSVC-CRT-style qsort for LLVM's array_pod_sort, as on the original's Windows host (docs/toolchain.md#the-windows-host)
gcc -O2 -shared -fPIC -o msqsort.so "$root/experiments/host-qsort/msqsort.c"
"$out/bin/clang" --version | head -1
