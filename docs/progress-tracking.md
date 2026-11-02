# Progress tracking

Progress is published on [decompilati.onl](https://decompilati.onl). This document describes what we measure and
how it gets reported.

**Status:** the report generator (`tools/report.py`, `make report`) and the CI workflow
(`.github/workflows/build.yml`) run on the repository's self-hosted Linux runner, with the APK fetched from a
password-protected copy. The workflow sets up pinned, rootless Nix Portable and uses `nix-shell` for build tools. Live:
the project is [grand-theft-auto-san-andreas-android-v2-10](https://decompilati.onl/projects/grand-theft-auto-san-andreas-android-v2-10), fed by the GitHub App from `main`'s runs; its badges are at the top of the
[README](../README.md) (`https://decompilati.onl/badge/grand-theft-auto-san-andreas-android-v2-10.svg`, and `/matching.svg`, `/functions.svg`, `/linked.svg`).

## What we measure

Primary target: `lib/armeabi-v7a/libGTASA.so`. Measured in **bytes of code**, using each function's symbol size.

| Field | Meaning for this project |
|---|---|
| `code.total` | Size of all functions we decompile. Baseline: **3,979,688 bytes** in 15,682 functions (see [binaries.md](binaries.md#code-size-armv7)); the first figure, 3,987,406 bytes in 15,721, wrongly counted 39 NDK library functions |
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

`tools/report.py` writes the report in **objdiff's report format** by default, because that's the only format
decompilati.onl's GitHub App reads from an artifact (`src/github_app.rs` in its source parses `objdiff::Report`). It
has one category per top-level area (Game, RenderWare, Platform) and one unit per file, named by its path in the area
(`Renderer/birds.cpp`). The site turns that into two levels of areas. `--format native` writes decompilati.onl's own
format instead, with the full three-level tree, for the API. What it counts:

- **Functions:** every function symbol of the original by its size, one per address. Each is assigned to the
  original object whose code ranges hold it (`config/units.csv`), and through it to an area.
- **The two unity builds:** `OSWrapperInt.cpp` and `OpenALSoftInt.c` are split by the file the DWARF says each
  function was defined in. The DWARF pass takes ~15 s.
- **Matching:** a function is `matching` when its unit builds from `src/` (or, for `OpenALSoftInt.c`, from
  `thirdparty/` through `config/thirdparty.csv`: its wrapper includes the decompiled `alConfigMob.c` from `src/`) and
  it isn't listed in `config/nonmatching.csv`. The listed ones are `non_matching`: decompiled, same size, taken from the original.
  This is only true after `make` reported the library identical, so `make report` depends on the compare.
- **Drafts in `wip/`:** a unit still linked from its piece counts the functions of its `wip/` draft that match the
  original's (user decision, 2026-10-26). `make compile` compiles each draft into `build/cc/wip` with the unit's flags
  (its headers come from `src/`); `tools/funcdiff.py --matching` lists the matching functions, the same comparison
  as `make diff`, into `build/wip-matching.csv`; `tools/report.py --wip-matching` counts them as `matching`. A draft
  that doesn't compile counts as nothing, and the build says so. They never count as linked.
- **Linked:** `code.linked` counts the units built entirely from `src/`, with nothing taken from the original.
- **Not counted yet:** `data`.

In the native format the areas go Game by directory, then file; RenderWare by SDK directory, then file; Platform as
OSWrapper, NVIDIA and OpenAL. That's three levels and ~635 areas, within the site's limits (4 levels, 2000 areas). In
objdiff's format, `non_matching` travels as `fuzzy_match_percent` (matched plus non-matching bytes over the total),
which the site turns back into bytes exactly.

**Sending it: the GitHub App, no API key** (user decision). decompilati.onl's GitHub App imports every
`<version>_report` artifact of each successful workflow run on the default branch, at the run's commit.
`.github/workflows/build.yml` does this:

1. It downloads the APK from a password-protected location (secrets `APK_URL`, `APK_USER`, `APK_PASSWORD`).
2. It keeps only `lib/armeabi-v7a/*.so`; the relink needs `libOpenAL32.so` and `libImmEmulatorJ.so` too.
3. It runs `make report` in `nix/ci-shell.nix`: devenv's tools without Ghidra and the like, on devenv's pinned
   nixpkgs.
4. On `main` (a push or a manual run), it uploads `build/report.json` as the `armv7_report` artifact.

**Fallback, from a local tree:** use this if the self-hosted runner is unavailable,
`tools/post-reports.sh` posts the reports through the API instead (`POST https://decompilati.onl/api/v1/progress`
with `Authorization: Bearer` and the key from `~/.config/gtadecomp-key`, never in the repository; user decision). It
takes `main`'s commits newer than the last successful `build.yml` run, builds each with `make report` in a worktree
(`../gtasa-report`, with its own `build/`) and posts it as version `armv7` with the commit's hash, subject and date
(`timestamp`, so the history lines up). Posted commits are kept in `~/.config/gtadecomp-posted`; `-n` lists what it
would post. Run it after each merge until CI is back; the GitHub App then takes over again.

It runs on `main` only. Pull requests are checked by `verify.yml` instead, which never runs a pull
request's own scripts where the secrets are, and upload nothing ([workflow.md](workflow.md#ci)). A run whose library differs fails before the report
step, so a broken `main` reports nothing. Past runs can be imported from the project dashboard ("Import history from
GitHub Actions") while GitHub keeps their artifacts (90 days).

Reference: [decompilati.onl docs](https://decompilati.onl/docs) ([report format](https://decompilati.onl/docs/report-format),
[objdiff & GitHub App](https://decompilati.onl/docs/objdiff)).

## Setup checklist

- [x] Write the report generator (`tools/report.py`, `make report`)
- [x] Add the CI workflow (`.github/workflows/build.yml`)
- [x] Host the APK behind a password (`https://gtasa.alma.mu/gtasa-v2.10.apk`, nginx basic auth on alexis.loading.es)
  and set the `APK_URL`, `APK_USER` and `APK_PASSWORD` repository secrets. The first CI run built identical
- [x] Register the project on decompilati.onl (needs a cover image); the repository is private, so it's added by
  name once the GitHub App is installed on it
- [x] Install the GitHub App on the repository, set the project's artifact setting on the dashboard to
  `armv7_report` (or `*`; empty imports nothing), and check that a run on `main` gets imported
