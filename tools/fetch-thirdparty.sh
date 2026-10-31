#!/usr/bin/env bash
# Download the upstream third-party sources into build/thirdparty and apply our configuration.
# Only libraries whose version and configuration are confirmed are included (docs/third-party.md).
set -euo pipefail
cd "$(dirname "$0")/.."
dest=build/thirdparty
mkdir -p "$dest"

fetch() {  # url sha256 dir
  local archive=$dest/$(basename "$1")
  [[ -f $archive ]] || curl -sfL -o "$archive" "$1"
  echo "$2  $archive" | sha256sum -c --quiet
  rm -rf "${dest:?}/$3"; mkdir -p "$dest/$3"
  tar xzf "$archive" -C "$dest/$3" --strip-components=1
}

fetch https://zlib.net/fossils/zlib-1.1.3.tar.gz cae5847bc0e1cf113d3f70d037400da3e47c2e2b7b1c96b0b08447a5fbb906f4 zlib-1.1.3
fetch https://www.ijg.org/files/jpegsrc.v6b.tar.gz 75c3ec241e9996504fe02a9ed4d12f16b74ade713972f3db9e65ce95cd27e35d jpeg-6b
cp thirdparty/jpeg-6b/jconfig.h "$dest/jpeg-6b/"
patch -s -d "$dest/jpeg-6b" -p1 < thirdparty/jpeg-6b/jmorecfg.h.patch
# NVIDIA's Tegra Android samples pack helpers (libs/jni, SDK v10.10), compiled into the OS wrapper's unity build
# (Code/Android/OSWrapperInt.cpp). NVIDIA no longer offers the pack; amitahire/Tegra_NDK_HeightMap has its libs/jni,
# fetched file by file at a pinned commit (only the files the unit includes) into nvidia-tegra-v10.10, then copied to
# nvidia-tegra with the game's changes (thirdparty/nvidia-tegra/oswrapper.patch, docs/third-party.md)
nv=$dest/nvidia-tegra-v10.10
nvurl=https://raw.githubusercontent.com/amitahire/Tegra_NDK_HeightMap/726c7809998e441aa0e0900b7520ce9fc73008ac/RollingWave3/libs/jni
while read -r sum file; do
  if [[ ! -f $nv/$file ]]; then
    mkdir -p "$(dirname "$nv/$file")"
    curl -sfL -o "$nv/$file.tmp" "$nvurl/$file"
    mv "$nv/$file.tmp" "$nv/$file"
  fi
  echo "$sum  $nv/$file" | sha256sum -c --quiet
done <<'END'
bf64f2784da6ce51dc220e76b19b353f3fe534efbd71fb2113789e7783df69c4 nv_global.h
2e6751186b15f23059d7c2408edd6f807d59e284bdcf0354334a220ed2f8d0bf nv_types.h
cc9c7dc4f6b3276559952d6a189d6b737ba4aa6a22c14c1863edadaca3301e5d nv_glesutil/nv_images.cpp
0c01e7c0cbace6b27c1c8affcc1b05bee9e126f9527eb7cfbc13676cf3e90093 nv_glesutil/nv_images.h
f6809ee430025b425a328c158b9320321cd3df7c316413c56d6f7843a7bfd5a9 nv_hhdds/nv_hhdds.cpp
9f012137326ea70b03fffa254ba871eeaee4154baf096191064571b48f2376c6 nv_hhdds/nv_hhdds.h
84f2eb5ffe04476a9c9debcefa85a5dd3218b0052627e78b790c6158b50dd9d0 nv_hhdds/nv_hhdds_internal.h
23a782c32b1bf3bfc532e2d2f4d45043957eae93439e25052cd7c2d35292c6b4 nv_log/nv_log.cpp
5e8fd071962c053d07138a4635581df911503abea6cb3433b7c492de5bb1f2d2 nv_log/nv_log.h
aa68e7d19c8975531a5bab0de1b21ee35e8a3bb0e22163de5ab2a720a9041c2d nv_math/nv_math.cpp
848fe8697f0a8cce3600eee3588a6e1e5cd042a95c938746e2a925b9b9b85e76 nv_math/nv_math.h
1c502a5d940ea5824645d4b0ef6b71b92c87225f36723bec0f51103febe4da6e nv_math/nv_matrix.cpp
cb6dbfd08f67f4049b7e37e48f5b8aa2d2075875da109b3f6a4969dccf027913 nv_math/nv_matrix.h
ce30d18fe989c81c887ace89d85cc348d3b846a1de62ca5d55dd070401683f85 nv_math/nv_quat.cpp
d8e3165edfadd07d5be032fad2a71c106f652e4edf9d6bae7949c94e6c23108b nv_math/nv_quat.h
11637a77ed7daad67d3f6213add0dff209da1a55700d9420fb406e12d3e71bce nv_shader/nv_shader.cpp
3b961e7a5a5d8e3cb1ca4261e3f3515f57f6789330f34e3ab5abc3532e5a327f nv_shader/nv_shader.h
END
rm -rf "${dest:?}/nvidia-tegra"; cp -r "$nv" "$dest/nvidia-tegra"
patch -s -d "$dest/nvidia-tegra" -p1 < thirdparty/nvidia-tegra/oswrapper.patch
# The original was linked on Windows, against the Windows NDK's libgcc.a (same code as the Linux NDK's, other debug
# info). Only that member is fetched from the 850 MB archive. tools/split.py uses it when it's there.
libgcc=$dest/ndk-r15c-windows/libgcc.a
if [[ ! -f $libgcc ]]; then
  mkdir -p "$(dirname "$libgcc")"
  python3 tools/zipmember.py https://dl.google.com/android/repository/android-ndk-r15c-windows-x86_64.zip \
    android-ndk-r15c/toolchains/arm-linux-androideabi-4.9/prebuilt/windows-x86_64/lib/gcc/arm-linux-androideabi/4.9.x/armv7-a/libgcc.a \
    "$libgcc.tmp"
  mv "$libgcc.tmp" "$libgcc"
fi
echo "749c8afaa67b31a307b52d54ca1f16e1d156163a663c4c96cfdcbc685a7b03e2  $libgcc" | sha256sum -c --quiet
# The original's compiler: the Windows NDK's clang.exe, which tools/cc.sh runs under wine (docs/toolchain.md), with
# the DLL it needs and its builtin headers, in the NDK's layout (toolchains/llvm/prebuilt/windows-x86_64, ~62 MB of
# the archive). Every file's sha256 is in thirdparty/ndk-r15c-windows/llvm.sha256
llvm=$dest/ndk-r15c-windows/llvm
sums=$PWD/thirdparty/ndk-r15c-windows/llvm.sha256
if ! (cd "$llvm" 2>/dev/null && sha256sum -c --quiet "$sums" >/dev/null 2>&1); then
  ndk=https://dl.google.com/android/repository/android-ndk-r15c-windows-x86_64.zip
  win=android-ndk-r15c/toolchains/llvm/prebuilt/windows-x86_64
  rm -rf "$llvm" "$llvm.tmp"
  python3 tools/zipmember.py "$ndk" --tree "$win/lib64/clang/5.0.300080/include" "$llvm.tmp/lib64/clang/5.0.300080/include"
  mkdir -p "$llvm.tmp/bin"
  for f in clang.exe libwinpthread-1.dll; do python3 tools/zipmember.py "$ndk" "$win/bin/$f" "$llvm.tmp/bin/$f"; done
  mv "$llvm.tmp" "$llvm"
fi
(cd "$llvm" && sha256sum -c --quiet "$sums")
echo "sources in $dest"
