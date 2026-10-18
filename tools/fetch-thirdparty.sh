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
echo "sources in $dest"
