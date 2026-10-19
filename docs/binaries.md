# Binaries

Analysis of the native code in `gtasa-v2.10.apk`.

## Contents of the APK

| File | Size | Notes |
|---|---|---|
| `lib/armeabi-v7a/libGTASA.so` | 63 MB | Game. **Primary matching target** |
| `lib/arm64-v8a/libGTASA.so` | 50 MB | Game, 64-bit |
| `lib/*/libSCAnd.so` | 7–9 MB | Rockstar Social Club SDK |
| `lib/armeabi-v7a/libOpenAL32.so`, `lib/arm64-v8a/libOpenAL64.so` | 5 / 18 MB | OpenAL Soft |
| `lib/armeabi-v7a/libImmEmulatorJ.so` | 1.3 MB | Immersion haptics. The only stripped library |
| `classes.dex` | 7 MB | Java wrapper; calls into `libGTASA.so` through 5–7 `Java_*` JNI exports |

The OBBs (`data/oob/com.rockstargames.gtasa/`, ~1.9 GB main + ~600 MB patch) contain game assets only.

`libGTASA.so` dependencies: `libSCAnd.so`, `libOpenAL32/64.so`, `libImmEmulatorJ.so` (armv7 only), and the
Android system libraries `libandroid`, `libc`, `libm`, `liblog`, `libEGL`, `libGLESv2`, `libOpenSLES`, `libstdc++`,
`libdl`.

## Architecture

| | armv7 | arm64 |
|---|---|---|
| ISA | ARMv7-A, Thumb-2 | AArch64 |
| FPU / SIMD | VFPv3, NEON | |
| Pointer size | 4 (same as the PC executable) | 8 |

## Debug info

Both `libGTASA.so` builds contain:

- **DWARF v4**: `.debug_info`, `.debug_abbrev`, `.debug_line`, `.debug_str`, `.debug_loc`, `.debug_ranges`,
  `.debug_pubnames`, `.debug_pubtypes`, `.debug_macinfo` (armv7 also has `.debug_frame` and `.debug_aranges`)
- **Unstripped symbol table** (`.symtab` / `.strtab`) with C++-mangled names

It's an optimised build with `-g`, not a debug build: ~82k inlined subroutine entries (arm64) and a large
`.debug_loc` show variables moving between registers.

### Compile units

715 compile units, all with the producer `Android clang version 5.0.300080 (based on LLVM 5.0.300080)`, built from
`C:\Projects\GTASANew\Code\AndNSight` (an NVIDIA Nsight Tegra Visual Studio project):

| Count | Source |
|---|---|
| 537 | Game code, `C:/Projects/GTASANew/Code/<Dir>/...` (`Vehicles/`, `Peds/`, `Task/`, `Weapons/`, `Audio/`, `FrontEnd/`, `Control/`, `Pipes/`, `win/`, ...) |
| 174 | Mobile RenderWare SDK, `../../RWMBR/SDK/...` (`driver/mbr`, `driver/common`, `rq/es2`, `gl2toes2`, ...) |
| 4 | Platform glue: `../../OSWrapper`, `../Android/OSWrapperInt.cpp`, `../Android/OpenALSoftInt.c`, `../Android/MPG123.c` |

Several compile units are third-party libraries compiled from source: OpenAL Soft 1.15.1, mpg123 1.13.3, libpng 1.6.34, zlib 1.1.3, libjpeg 6b and NVIDIA Tegra samples code. See [third-party.md](third-party.md).

To list them:

```sh
llvm-dwarfdump --debug-info lib/armeabi-v7a/libGTASA.so | grep -A3 DW_AT_producer | grep DW_AT_name
```

### Types

DWARF entry counts in the arm64 build. These include duplicates across compile units and forward declarations, so
the number of distinct types is lower:

| Tag | Count |
|---|---|
| `class_type` | ~18.8k |
| `structure_type` | ~18.7k |
| `enumeration_type` | ~6.2k |
| `union_type` | ~1k |
| `typedef` | ~95k |
| `member` | ~158k |
| `subprogram` | ~540k |

Definitions are complete, with sizes, base classes and member offsets. Example, `CPed`:

| | armv7 | arm64 |
|---|---|---|
| Size | `0x7A4` | `0x988` |
| Base class | `CPhysical` | `CPhysical` |
| Named members | 90 | 90 |

arm64 member offsets include `m_PedAudioEntity` at `0x198`, `m_pPedIntelligence` at `0x538`, `m_pPlayerData` at
`0x540`, `m_nPedState` at `0x54C` and `m_nPedFlags` at `0x584`. `CVehicle` is `0x758` bytes on arm64.

```sh
llvm-dwarfdump --name=CPed --show-children lib/armeabi-v7a/libGTASA.so
```

## Code size (armv7)

| | Value |
|---|---|
| `.text` section | `0x446D68` (4,484,456 bytes) |
| Functions (`STT_FUNC`, unique addresses) | 17,201 |
| Function code (sum of symbol sizes) | 4,479,254 bytes |
| `.rodata` | `0x3797C` (227,708 bytes) |
| `.data` | `0x38D85` (232,837 bytes) |
| `.data.rel.ro` | `0xDC90` (56,464 bytes) |
| `.bss` | `0x3E6230` (4,088,368 bytes) |

Functions are counted from `.symtab` by unique address (Thumb bit cleared), including weak symbols for inline and
template functions. The difference from `.text` is PLT stubs and padding.

Split by origin, from `tools/cu_coverage.py` (which assigns every function to the compile unit covering its address):

| Origin | Functions | Bytes | Counted in progress |
|---|---|---|---|
| Game (`C:/Projects/GTASANew/Code`) | 13,318 | 3,553,956 | Yes |
| RenderWare mobile (`RWMBR`, without libpng/zlib) | 1,905 | 355,236 | Yes, as its own area |
| Platform: War Drum OS wrapper, plus third-party code with no available source (NVIDIA NvEvent, modified NVIDIA file helpers, OpenAL `alConfigMob.c`) | 459 | 70,496 | Yes |
| Third-party libraries with available source | 1,477 | 491,788 | No, built from source. See [third-party.md](third-party.md) |
| NDK libraries: libandroid_support (musl stdio and multibyte) and libgcc's `_arm_cmpdf2` | 39 | 7,718 | No, the NDK's own code. Counted as Game until 2026-10-20 (`tools/report.py` found it) |
| CRT stubs (no compile unit) | 3 | 60 | No |
| **Total** | **17,201** | **4,479,254** | |

Largest game directories: `Control` (528 KB), `Core` (514 KB), `Task` (485 KB), `FrontEnd` (386 KB),
`Vehicles` (324 KB), `Renderer` (282 KB), `Peds` (213 KB), `Audio` (200 KB).
