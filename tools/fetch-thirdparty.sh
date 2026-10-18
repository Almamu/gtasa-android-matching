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
echo "sources in $dest"
