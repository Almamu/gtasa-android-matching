# Progress tracking

Progress is published on [decompilati.onl](https://decompilati.onl). This document describes what we measure and
how it gets reported.

**Status:** not set up yet. The project isn't registered, and there's no report generator yet.

## What we measure

Primary target: `lib/armeabi-v7a/libGTASA.so`. Measured in **bytes of code**, using each function's symbol size.

| Field | Meaning for this project |
|---|---|
| `code.total` | Size of all functions we decompile. Baseline: **3,987,406 bytes** in 15,721 functions (see [binaries.md](binaries.md#code-size-armv7)) |
| `code.matching` | Size of functions whose compiled code is identical to the original |
| `code.non_matching` | Size of functions that are decompiled and functionally equivalent, but don't match yet |
| `code.linked` | Size of compile units that are fully matching and linked from our source alone |
| `functions.total` / `functions.matching` | Function counts |
| `data.total` / `data.done` | `.rodata`, `.data`, `.data.rel.ro` owned by decompiled units |

Third-party libraries we can build from upstream source (OpenAL Soft 1.15.1, libpng 1.6.34, zlib 1.1.3,
mpg123 1.13.3, libjpeg 6b and part of the NVIDIA samples code: 1,477 functions, 491,788 bytes) are **excluded** from
every figure. See [third-party.md](third-party.md). They still have to match for a matching `libGTASA.so`, but that's
tracked in that document, not on decompilati.onl. Third-party code with no available source is counted.

Open questions:

- arm64 could be reported as a second `version` later, once armv7 is under way.

## Areas

decompilati.onl draws a map of areas (up to 4 levels deep). Ours will mirror the original source tree from the DWARF
compile units, so each tile corresponds to a real directory or file:

```
Game                 C:/Projects/GTASANew/Code/...   3,561,674 bytes
├── Control
├── Core
├── Task
├── FrontEnd
├── Vehicles         Automobile.cpp, Bike.cpp, Heli.cpp, ...
├── ...
RenderWare (RWMBR)   ../../RWMBR/SDK/...                355,236 bytes
├── driver
├── rq
├── gl2toes2
├── ...
Platform                                                 70,496 bytes
├── OSWrapper        War Drum OS wrapper                 50,002 bytes
├── NVIDIA           nv_event, nv_syscaps, nv_util,      19,786 bytes
│                    nv_file, nv_apk_file
└── OpenAL           alConfigMob.c                          708 bytes
```

RenderWare is third-party code too, but has no available source, so it's decompiled and counted as its own area.

Each function is assigned to an area through the compile unit that contains its address (`DW_AT_low_pc` /
`DW_AT_ranges`). Mixed compile units (`OSWrapperInt.cpp`, `OpenALSoftInt.c`) are split by the source file each
function is declared in, and sourceable third-party files are excluded.

## Reporting

Two options, depending on the diffing tool we pick:

1. **objdiff report.** If we use objdiff, send its `report.json` unchanged (`progress_categories` become areas), or
   let the decompilati.onl GitHub App import a `<version>_report` workflow artifact.
2. **Custom report.** A script builds the JSON directly, from the DWARF compile units and our diff results.

Either way, CI sends it from the main branch only:

```sh
curl -X POST "https://decompilati.onl/api/v1/progress?commit=$GITHUB_SHA" \
  -H "Authorization: Bearer $DECOMP_API_KEY" \
  -H "Content-Type: application/json" \
  --data @report.json
```

The API key is shown once when the project is registered. Store it as the `DECOMP_API_KEY` CI secret.

Reference: [decompilati.onl docs](https://decompilati.onl/docs) ([getting started](https://decompilati.onl/docs/getting-started),
[report format](https://decompilati.onl/docs/report-format), [objdiff](https://decompilati.onl/docs/objdiff)).

## Setup checklist

- [ ] Create a public GitHub repository for the project (needed for the GitHub App, history import and commit lists)
- [ ] Register the project on decompilati.onl (needs a cover image) and save the API key as a CI secret
- [ ] Write the report generator
- [ ] Add the CI step
- [ ] Send a first report (0% matching) to establish the baseline
