# Third-party code

`libGTASA.so` statically includes several third-party libraries. They were compiled from source with the rest of
the game, so they have DWARF compile units and debug info like the game code. Only 3 CRT stubs (`__on_dlclose`,
`__atexit_handler_wrapper`, `atexit`) have no compile unit.

**Policy:**

- Third-party code that we can get the source for is **not decompiled and not counted** in progress. We build it from
  upstream source instead. It still has to match, because a matching `libGTASA.so` needs it, so each library is
  verified against the original once (see [Verifying a library](#verifying-a-library)).
- Third-party code with **no available source** is decompiled and counted, like game code. RenderWare is counted as
  its own area.

Sizes are for the armv7 build, from `tools/cu_coverage.py`.

## Sourceable libraries: built from source, not counted

| Library | Version | Location in the original tree | Functions | Bytes | Source |
|---|---|---|---|---|---|
| OpenAL Soft | **1.15.1** + Apportable's Android AudioTrack backend | `C:/Projects/OSWrapper/OAL/Soft/`, built as one unit through `../Android/OpenALSoftInt.c` | 411 | 171,190 | [openal-soft 1.15.1](https://openal-soft.org/openal-releases/openal-soft-1.15.1.tar.bz2), plus `android.c`, `audiotrack.c`, `apportable_openal_funcs.h` from [apportable/openal-soft](https://github.com/apportable/openal-soft) |
| libpng | **1.6.34** | `../../RWMBR/SDK/tool/png/lpng1012/` (the directory still has the name of the old 1.0.12 copy) | 438 | 116,732 | [libpng 1.6.34](https://sourceforge.net/projects/libpng/files/libpng16/older-releases/1.6.34/) |
| zlib | **1.1.3** | `../../RWMBR/SDK/tool/png/zlib113/` | 75 | 26,556 | [zlib.net/fossils](https://zlib.net/fossils/) |
| mpg123 (libmpg123) | **1.13.3** | `C:/Projects/OSWrapper/MPG123/mpg123-1.13.3/`, built as one unit through `../Android/MPG123.c` | 272 | 103,826 | [mpg123 1.13.3](https://sourceforge.net/projects/mpg123/files/mpg123/1.13.3/) |
| IJG libjpeg | **6b** | `jpeg/` (uppercase 8.3 file names, compiled as C++) | 192 | 48,760 | [jpegsrc.v6b.tar.gz](https://www.ijg.org/files/jpegsrc.v6b.tar.gz) |
| NVIDIA Tegra samples helpers: math, DDS, images, shaders, log, threads | Unconfirmed pack version | `C:/Projects/OSWrapper/OS_AND/BUILD/jnilibs/` `nv_math`, `nv_hhdds`, `nv_glesutil`, `nv_shader`, `nv_log`, `nv_thread` | 89 | 24,724 | NVIDIA Tegra Android Samples Pack `libs/jni/`. A later pack's copy is at [amitahire/Tegra_NDK_HeightMap](https://github.com/amitahire/Tegra_NDK_HeightMap/tree/master/RollingWave3/libs/jni) |
| **Total** | | | **1,477** | **491,788** | |

### Version evidence

- **OpenAL Soft 1.15.1:** the binary contains `1.1 ALSOFT 1.15.1`, the string `alGetString(AL_VERSION)` returns.
  Every OpenAL source file in the binary exists in the 1.15.1 release except three: `android.c` and `audiotrack.c`
  (Apportable's AudioTrack backend, which Apportable's own fork has, but on top of the older 1.12.854) and
  `alConfigMob.c` (no public source, see below). So it's **upstream 1.15.1 with Apportable's backend added**, not
  Apportable's fork.
- **libpng 1.6.34:** `libpng version 1.6.34 - September 29, 2017` string, and 1.6-only functions such as
  `png_colorspace_*` are present.
- **zlib 1.1.3:** `deflate 1.1.3` / `inflate 1.1.3` copyright strings, and the old `inflate_blocks` / `inflate_codes`
  internals that zlib 1.2 removed.
- **mpg123 1.13.3:** the version is in the source path.
- **libjpeg 6b:** the `jpeg_compress_struct` layout is pre-v7 (has `script_space`, lacks v7's `scale_num`,
  `jpeg_width`, ...). It has `jpeg_write_m_header` and `jpeg_write_m_byte`, which 6a doesn't, and every libjpeg function
  in the binary exists in 6b. (Version 6 itself is no longer downloadable, but it predates 6a.)
- **NVIDIA helpers:** every function in these six files exists by name in the later samples pack. Names don't prove
  the code is identical, and the pack version the game used is unknown.

### Build notes

- **Unity builds:** OpenAL Soft and mpg123 are built through a single `.c` file in `../Android/` that `#include`s all
  the library sources. We should do the same, because it affects inlining and function order.
- **libjpeg configuration:** see [libjpeg 6b configuration](#libjpeg-6b-configuration) below. The `.C` files were
  compiled as C++, so their symbols are C++-mangled.
- **mpg123 configuration:** built with a custom `Mobile/mpg123.h.in`.
- **Headers game code includes:** until OpenAL Soft and mpg123 are fetched and built, the game's audio units include
  hand-written, partial copies at the original paths: `src/OSWrapper/OAL/Soft/AL/al.h` and
  `src/OSWrapper/MPG123/mpg123/Mobile/mpg123.h.in`. Their types and enums are from the DWARF; the constants and
  prototypes are from the libraries' public APIs (OpenAL 1.1, mpg123 1.13.3). Replace them with the real headers
  once the libraries are built from upstream.
- **Glue code isn't library code:** `jpeg/jpeg.cpp` (18 functions) and `RWMBR/SDK/tool/png/rtpng.cpp` (7 functions)
  are game and RenderWare code around the libraries, so they're decompiled and counted. `jpeg.cpp` (from source
  since 2026-10-19) includes libjpeg's own `jpeglib.h`, configured as below, from `build/thirdparty/jpeg-6b`
  (`tools/configure.py`'s `INCLUDES`), so the build needs `tools/fetch-thirdparty.sh` for it too.
- **Mixed unity build:** the NVIDIA helpers are compiled into the OS wrapper's unity build
  (`../Android/OSWrapperInt.cpp`) together with War Drum's code. Functions are split by the source file they're
  declared in.
- **War Drum renamed the NVIDIA files:** the samples pack has `nv_file.c`, `nv_apk_file.c` and `nv_thread.c`; the game
  has `.cpp` versions, and `nv_apk_file` is in its own directory.

## Not sourceable: decompiled and counted

| Code | Area | Functions | Bytes | Why |
|---|---|---|---|---|
| RenderWare mobile (`../../RWMBR/SDK`, without libpng/zlib) | RenderWare | 1,905 | 355,236 | Proprietary (Criterion/EA), ported to OpenGL ES by War Drum. No legitimate source. [librw](https://github.com/aap/librw) is a useful open reimplementation for reference but won't match |
| War Drum OS wrapper (`OS_AND`, `OS_BASE`, `war_*`, Immersion glue) | Platform | 377 | 50,002 | Proprietary, no source |
| NVIDIA NvEvent framework: `nv_event`, `nv_syscaps`, `nv_util` | Platform | 47 | 17,770 | From an older samples pack (with `com.nvidia.devtech.NvEventQueueActivity` on the Java side). NVIDIA later rewrote NvEvent incompatibly, and no public copy of the old version was found. The copies on GitHub are in SA-MP mods built on this game, so they may be reconstructions |
| NVIDIA file helpers: `nv_file`, `nv_apk_file` | Platform | 22 | 2,016 | Modified by War Drum: `NvFIsApkFile` and `FindFileName` aren't in any public copy |
| OpenAL Soft `alConfigMob.c` | Platform | 13 | 708 | Custom configuration code, not in upstream or Apportable's fork |
| **Total** | | **2,364** | **425,732** | |

If a source turns up for any of these (for example the old NVIDIA pack), move it to the table above.

## libjpeg 6b configuration

Recovered by building with every combination of the `jmorecfg.h` switches and keeping whatever matched more code
(the source files missing from the binary gave the starting point). With these settings (and `__ANDROID_API__=24`, see [toolchain.md](toolchain.md#confirmed)) 186 of 189 functions
match.

`jconfig.h`:

```c
#define HAVE_PROTOTYPES
#define HAVE_UNSIGNED_CHAR
#define HAVE_UNSIGNED_SHORT
#define HAVE_STDDEF_H
#define HAVE_STDLIB_H
#define HAVE_BOOLEAN
typedef unsigned char boolean;  /* stock 6b uses int; the original structs have 1-byte booleans */
```

`jmorecfg.h` changes from stock 6b:

| Setting | Stock | Original |
|---|---|---|
| `INT32` | `long` | **`int`** (same size; shows in the mangled names of `jpeg_huff_decode` and `jpeg_fill_bit_buffer`) |
| `MAX_COMPONENTS` | 10 | **4** |
| `RGB_PIXELSIZE` | 3 | **4** (RGBA output) |
| `DCT_ISLOW_SUPPORTED`, `DCT_IFAST_SUPPORTED` | defined | **undefined** (float DCT only) |
| `C_MULTISCAN_FILES_SUPPORTED`, `C_PROGRESSIVE_SUPPORTED` | defined | **undefined** |
| `D_MULTISCAN_FILES_SUPPORTED`, `D_PROGRESSIVE_SUPPORTED` | defined | **undefined** |
| `INPUT_SMOOTHING_SUPPORTED` | defined | **undefined** |
| `SAVE_MARKERS_SUPPORTED` | defined | **undefined** |
| `IDCT_SCALING_SUPPORTED` | defined | **undefined** |
| `UPSAMPLE_MERGING_SUPPORTED` | defined | **undefined** |
| `QUANT_1PASS_SUPPORTED`, `QUANT_2PASS_SUPPORTED` | defined | **undefined** |
| `ENTROPY_OPT_SUPPORTED` | defined | defined |

`BLOCK_SMOOTHING_SUPPORTED` makes no difference, since it only matters for progressive JPEG.

Files compiled: all of 6b's library files except `jcphuff.c`, `jdphuff.c`, `jdmerge.c`, `jquant1.c`, `jquant2.c`,
`jfdctint.c`, `jfdctfst.c`, `jidctint.c`, `jidctfst.c`, `jidctred.c` and the memory managers other than
`jmemnobs.c`.

Remaining 3 mismatches, which look like source changes rather than configuration (`output_message` matched once the
headers were API 24's, where `stderr` is a symbol):

- `jpeg_std_error`: the message table was cut down. `last_jpeg_message` is 1 instead of 123, and
  none of libjpeg's message strings are in the binary.
- `encode_mcu_huff`, `start_pass_huff` (`jchuff.c`): not investigated yet.

## Verifying a library

For the libraries done so far, this is scripted: `tools/fetch-thirdparty.sh` downloads the sources into
`build/thirdparty` (checking their hashes) and applies our configuration from `thirdparty/`, then
`tools/verify-thirdparty.sh` builds them with the original flags and diffs them.

1. Get the upstream source for the identified version.
2. Build it with the original toolchain and flags (and as a unity build where the original was one).
3. Diff each function against the original.
4. If everything matches, the library is done. If not, either the version is wrong or there are local changes:
   record them as patches.

Status:

| Library | Version confirmed | Source obtained | Matches |
|---|---|---|---|
| OpenAL Soft 1.15.1 + Apportable backend | ✅ | ⬜ | ⬜ |
| libpng 1.6.34 | ✅ | ⬜ | ⬜ |
| zlib 1.1.3 | ✅ | ✅ | ✅ 75/75, unmodified upstream |
| mpg123 1.13.3 | ✅ | ⬜ | ⬜ |
| libjpeg 6b | ✅ | ✅ | 🚧 186/189, with the configuration above |
| NVIDIA helpers (math, DDS, images, shaders, log, threads) | ⬜ pack version unknown | ⬜ | ⬜ |
