# Headers from DWARF

`tools/dwarf2h.py` generates C/C++ headers for every type, global and function the game declares, from the DWARF in
`libGTASA.so`. They're **generated, not committed**: they live in `build/dwarf-headers/` and are rebuilt from the
binary. Whether they become the project's source headers (and how they're cleaned up) is part of the source-layout
decision, still open.

```sh
python tools/dwarf2h.py lib/armeabi-v7a/libGTASA.so            # writes build/dwarf-headers (~25 s, cached after)
python tools/dwarf2h.py lib/armeabi-v7a/libGTASA.so --check    # also compiles every header and its layout checks
python tools/dwarf2h.py lib/armeabi-v7a/libGTASA.so --only Maths/   # just some headers
```

It parses `llvm-dwarfdump --debug-info` as a stream (5 s for the dump, ~20 s to process), which is far faster than
pyelftools. The merged model is cached in `build/.cache/dwarf2h-*.pickle`; delete it after changing the extractor.

## Layout

One header per original file, mirroring the original tree. Paths are normalised (`AndNSight/../../RWMBR` becomes
`RWMBR`, backslashes become slashes) and case variants merged, since they're Windows paths (`Matrix.h` and `matrix.h`
are one file; the most common spelling wins).

| Original | Generated |
|---|---|
| `C:/Projects/GTASANew/Code/...` | `Code/...` |
| `C:/Projects/GTASANew/RWMBR/...` | `RWMBR/...` |
| `C:/Projects/OSWrapper/...` (and one stray `GTASANew/OSWrapper`) | `OSWrapper/...` |
| `C:/Projects/GTASANew/SC/...` | `SC/...` |
| `C:/NVPACK/android-ndk-r15c/...` | not generated; becomes `#include <...>` |
| A source file, e.g. `Code/Core/General.cpp` | `Code/Core/General.cpp.h`: types local to that file, and the functions and globals defined there |
| Template instance `CPool<CPed, CCopPed>` | `Code/Templates/Pool.h.inst/CPool_CPed_CCopPed.h`, an explicit specialization |
| Primary template declarations | `<template header>.inst/templates.h` |

Within a header, declarations are in original line order. Classes keep `class`/`struct`, member order (data and
methods interleaved by line), access, `virtual` with the vtable slot as a comment, `static`, `const`, `explicit`,
bitfields, and member offsets as comments. Parameter names come from the function definitions where any compile unit
has one. Free functions in C++ units without a mangled name are `extern "C"`.

Includes are derived from use: a type used by value (member, base, typedef target) includes its header; one used only
through a pointer or reference gets a forward declaration, except nested types, which can't be forward-declared.

## Checking

`--check` compiles every header on its own (`tools/cc.sh -fsyntax-only`), then, for each header that compiles, a file
with `static_assert`s of `sizeof` and every non-bitfield member `offsetof` against the DWARF. Results go to
`build/dwarf-headers/check.log`.

Current result (2026-10-18):

| | |
|---|---|
| Headers generated | 1,284 (1,183 original files, 101 template instances) |
| Compile on their own | **1,252 / 1,284** (97.5%) |
| Layout checks pass | **752 / 753** headers with complete types, **14,241** asserts |

Compiling `experiments/flags/Matrix.cpp`'s functions against the generated `Maths/matrix.h` instead of its hand-written
class gives the same 20/22 matches, so the headers are usable for matching.

## What DWARF can't give

| Missing | What the generator does |
|---|---|
| Macros (no `-g3`) | Nothing. Constants that were `#define`s are gone |
| Inline function bodies (`CVector::MagnitudeSqr`, `CMatrix::GetRight`, ...) | Declared, not defined. They have to be written |
| Default arguments | Not emitted |
| Template definitions | Only instances exist. Each instance becomes an explicit specialization (exact layout, compiles), with the primary declared from the instance's parameter names. Member function template instances (`Get<unsigned int>`) become comments. One template that's used but never defined (`SArray`) gets a guessed primary |
| Access of nested types | clang doesn't record it; nested types are emitted `public` |
| The original `#include` structure | Derived from use instead |
| Initialisers of `static const` variables | Emitted as comments |
| `#pragma pack` | **Inferred**: a record whose member offsets or size don't fit natural alignment gets the largest `#pragma pack(N)` that reproduces them. Three records need it: `CObjectSaveStructure` (pack 2), `TextureListingContainer` and `TextureDatabaseEntry` (pack 1) |

## Known failures

The 32 headers that don't compile, by cause:

- **A class holding a template instance of its own nested type**, e.g. `ZIPFile` with `OSArray<ZIPFile::ZipEntry>`,
  `SelectScreen`, `FlowScreen`, `CAEMP3BankLoader`. An explicit specialization can't be placed between the nested type
  and the member; this needs real template definitions.
- **Types defined in RenderWare platform sources** used by value in headers (`SkinPlatformData`, `SkinGlobalPlatform`,
  `MatFXDualData`, `MatFXBumpMapData`): the defining file is a `.cpp.h` that includes the header back.
- **zlib's two `struct internal_state`s** (deflate and inflate each define their own). zlib is built from upstream, so
  this doesn't matter.
- A handful of NDK internal headers (`asm/signal.h` without `size_t`) and `va_list` redefinitions.

The one layout failure is OpenAL Soft's `ALsource` (`Hrtf` and later members are at the wrong offsets). OpenAL Soft is
built from upstream with its own headers. Cause **unconfirmed**; probably how its `ALIGN(16)` members were declared.

## Next

- Reconstruct template definitions (compare instances to find which member types depend on the parameters), which
  would also fix the nested-instance cycles.
- Decide whether these headers become the project's source headers, and how to curate them (the source layout step).
