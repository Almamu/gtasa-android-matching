#!/usr/bin/env bash
# Build the confirmed third-party libraries with the original flags and diff them against libGTASA.so.
# The sources are the copies committed under thirdparty/. Expected: zlib 75/75, libjpeg 186/189 (docs/third-party.md).
# zlib is also linked from source by `make` (config/thirdparty.csv); this checks each library on its own, also those
# not linked yet.
set -euo pipefail
cd "$(dirname "$0")/.."
src=thirdparty out=build/obj/thirdparty orig=lib/armeabi-v7a/libGTASA.so
export src out

# file lists from the original's DWARF compile units
zlib="adler32 compress crc32 deflate gzio infblock infcodes inffast inflate inftrees infutil trees uncompr zutil"
jpeg="jcapimin jcapistd jccoefct jccolor jcdctmgr jchuff jcinit jcmainct jcmarker jcmaster jcomapi jcparam jcprepct
  jcsample jctrans jdapimin jdapistd jdatadst jdatasrc jdcoefct jdcolor jddctmgr jdhuff jdinput jdmainct jdmarker
  jdmaster jdpostct jdsample jdtrans jerror jfdctflt jidctflt jmemmgr jmemnobs jutils"

printf '%s\n' $zlib | xargs -P "$(nproc)" -I{} tools/cc.sh --lib --c "$src/zlib-1.1.3/{}.c" "$out/zlib/{}.o" -w
printf '%s\n' $jpeg | xargs -P "$(nproc)" -I{} tools/cc.sh --lib --c++ "$src/jpeg-6b/{}.c" "$out/jpeg/{}.o" -w

for lib in zlib jpeg; do
  echo "== $lib"
  python tools/funcdiff.py -q "$orig" "$out/$lib"/*.o || true
done
