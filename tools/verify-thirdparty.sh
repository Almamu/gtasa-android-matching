#!/usr/bin/env bash
# Build the confirmed third-party libraries with the original flags and diff them against libGTASA.so.
# The sources are the copies committed under thirdparty/. Expected: zlib 75/75, libjpeg 189/189, libpng
# 438/438 (docs/third-party.md).
# All three are also linked from source by `make` (config/thirdparty.csv); this checks each library on its own, also
# libraries not linked yet. funcdiff ignores the bytes the linker fills in, so a call to another function (libjpeg's
# jmemnobs.c calls the game's CMemoryMgr, not malloc) only shows in `make`'s compare.
set -euo pipefail
cd "$(dirname "$0")/.."
src=thirdparty out=build/obj/thirdparty orig=lib/armeabi-v7a/libGTASA.so
export src out

# file lists from the original's DWARF compile units
zlib="adler32 compress crc32 deflate gzio infblock infcodes inffast inflate inftrees infutil trees uncompr zutil"
jpeg="jcapimin jcapistd jccoefct jccolor jcdctmgr jchuff jcinit jcmainct jcmarker jcmaster jcomapi jcparam jcprepct
  jcsample jctrans jdapimin jdapistd jdatadst jdatasrc jdcoefct jdcolor jddctmgr jdhuff jdinput jdmainct jdmarker
  jdmaster jdpostct jdsample jdtrans jerror jfdctflt jidctflt jmemmgr jmemnobs jutils
  jcphuff jdmerge jdphuff jfdctfst jfdctint jidctfst jidctint jidctred jquant1 jquant2"
png="png pngerror pngget pngmem pngpread pngread pngrio pngrtran pngrutil pngset pngtrans pngwio pngwrite pngwtran
  pngwutil"

printf '%s\n' $zlib | xargs -P "$(nproc)" -I{} tools/cc.sh --lib --c "$src/zlib-1.1.3/{}.c" "$out/zlib/{}.o" -w
printf '%s\n' $jpeg | xargs -P "$(nproc)" -I{} tools/cc.sh --lib --c++ "$src/jpeg-6b/{}.c" "$out/jpeg/{}.o" -w
# libpng with config/thirdparty.csv's flags: zlib's headers, no NEON code and the game's -ffinite-math-only
printf '%s\n' $png | xargs -P "$(nproc)" -I{} tools/cc.sh --lib --c "$src/libpng-1.6.34/{}.c" "$out/png/{}.o" -w \
  -I"$src/zlib-1.1.3" -ffinite-math-only -DPNG_ARM_NEON_OPT=0

for lib in zlib jpeg png; do
  echo "== $lib"
  python tools/funcdiff.py -q "$orig" "$out/$lib"/*.o || true
done
