# Implementation Plan: Embedded Mod Toolkit

**Branch**: `001-embedded-mod-toolkit` | **Date**: 2026-11-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/001-embedded-mod-toolkit/spec.md`

## Summary

Every game build (Android armv7 and arm64, Linux i686 and x86-64, Windows x86 and x86-64) embeds a toolkit that
loads WebAssembly mods with WAMR's interpreter. Mods reach the game only through a versioned, add-only ABI of
fixed-width values and the game's own script handles; hooks get into the game builds through link-time wrapping or
configure-time patches, never through `src/`, so the matching builds stay byte-identical. The first release covers
observing, changing and replacing game behaviour (with conflicts detected at load), sandboxed file areas and
permitted networking. Android gets its first game build: the proven matching objects plus the toolkit, linked
separately and put into the player's own APK. A Linux prototype (WAMR 2.4.5, i386) already ran a mod in the real
game ([research.md](research.md)).

## Technical Context

**Language/Version**: C++14 and C99 for the toolkit and WAMR (compiled by each game build's compiler: NDK r15c
clang for Android, the port's clang for Linux, the PC port's compiler for Windows); mods in any language with a
wasm32 target (the SDK supports C and C++ with clang ≥ 21 and lld).

**Primary Dependencies**: WAMR 2.4.5 (vendored, `thirdparty/wamr/`, research R1–R2); the game's own OS wrapper
(files, zip reader) and pools; SDL2 only where the port already uses it.

**Storage**: files: mod packages and settings in `mods/`, per-mod data areas, all in the game's user area
(contracts/package.md).

**Testing**: the host test program with the game stubbed (CTest), unattended headless game runs per platform
(`GTASA_MODS_TEST=newgame`; Android in the emulator, R15), and the matching builds' existing `make` checks (research R12–R13).

**Target Platform**: Android armv7 and arm64 (API 24 headers, as the game), Linux i686 (today) and x86-64, Windows
x86 and x86-64 (once the PC port plays).

**Project Type**: an embedded runtime library plus an SDK, built into the existing game builds.

**Performance Goals**: example mods add < 2% to frame time (SC-004); boundary crossing ≈ 25–40 ns and interpreted
code ≈ 10× native measured on i686 (research R1); per-callback instruction budgets (R6).

**Constraints**: matching builds byte-identical, `src/` untouched (Principle II); one mod file for every build
(Principle I); deterministic limits (instruction counts, not time); network never blocks the frame; no game files in
the repository or releases.

**Scale/Scope**: six game builds; interface version 1 of about 30 functions and the first hook points; tens of mods
loaded at once.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-checked after Phase 1 design (below).*

| Principle | Check | Status |
|---|---|---|
| I. Cross-platform mod compatibility | One `.gtamod`/`.wasm` for every build; architecture-neutral format; fixed-width ABI, handles not pointers (contracts/mod-abi.md); no address dependence; every interface function and hook must exist on every playable platform (contracts/hooks.md) | Pass |
| I. Platforms that don't play yet | Linux x86-64 and Windows are dependencies: the ABI and hook table are designed for them (R2, R4), nothing in the interface relies on one platform | Pass |
| II. Two builds, one source | Toolkit links into `build/game/` and the ports only; `--wrap` and configure-time patched copies; `make`/`make ARCH=arm64` rules unchanged; quickstart step 0 checks it | Pass |
| III. One source tree | Game logic stays in `src/`; toolkit in `toolkit/`, per-platform parts in its backends and `port/<platform>` | Pass |
| IV. Evidence from the binary | Interface names and hook functions from `src/`'s DWARF names (contracts/hooks.md); handles are the game's own scheme | Pass |
| V. Verified on every target | Host tests, unattended runs per platform with the same mod files, matching checks; Android, which the CI can't run, tested locally in the emulator and reported ran or skipped, as V allows (v1.5.0) | Pass |
| Constraints | No game files (mkgame-apk works on the player's copy); WAMR vendored under `thirdparty/` with `VENDOR.md`, built by our rules, its scripts never run | Pass |

Note on V: the CI can't run Android, so the Android game builds are tested locally in the emulator (research R15,
maintainer decision: not a merge requirement), both ABIs through its ARM translation, and on real devices before a
release. Principle V (v1.5.0) allows this for platforms the CI can't run: each pull request states whether its
Android run happened, and a release is tested on Android first.

**Post-design re-check**: the design adds `toolkit/`, a `make game` target and `tools/mkgame-apk.sh`; none changes
the matching builds or `src/`. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/001-embedded-mod-toolkit/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── mod-abi.md
│   ├── manifest.md
│   ├── package.md
│   └── hooks.md
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
toolkit/                       # shared by every game build (moved out of the prototype's port/linux/toolkit/)
├── core/                      # loader, manifest, conflicts, budgets, handles, files, network, log
├── api/                       # interface version 1: one file per area (files, net, drawing); classes.csv
├── hooks.csv                  # hook table (contracts/hooks.md)
├── wamr_config.h              # the one WAMR configuration (research R2)
├── wamr.cmake, wamr.mk, wamr-sources.txt  # WAMR's sources and per-platform shim, for CMake and Make
├── toolkit.cmake              # the ports' include (core, backend, WAMR, generated hooks)
├── game.mk                    # `make game ARCH=...`, included by the Makefile
├── gen/                       # generators: hooks.csv → wrappers and link flags; classes.csv → natives and SDK
├── backend/                   # per-platform: android/, linux/, windows/ (sockets, paths, logging)
├── game/                      # the game side of toolkit/api/game.h, from src/'s headers (the same in every build)
├── host/                      # host test program with the game stubbed
├── sdk/
│   ├── gta_mod.h, gta_mod.hpp # the ABI (contracts/mod-abi.md); C functions and C++ handle classes
│   ├── build-mods.sh, shell.nix
│   └── examples/, tests/      # example and test mods
└── README.md
thirdparty/wamr/               # vendored WAMR 2.4.5 + VENDOR.md
port/linux/                    # GTASA_MODS option includes toolkit/
port/windows/                  # later: the PC port, with GTASA_MODS
tools/mkgame-apk.sh            # player's APK → modding-enabled APK
tools/wrapcheck.py             # same-object calls `--wrap` would miss
tools/mods-check.sh, tools/mods-compare.py  # every build's test mods, verdicts compared
tools/android-emu.sh           # headless emulator run of the Android game builds (research R15)
nix/android-emu.nix            # the emulator and system image, from nixpkgs' androidenv
Makefile, tools/configure.py   # new `make game ARCH=...` target; matching rules unchanged
docs/modding.md                # guide for players and modders
docs/modding-api.md            # generated interface reference (genapidoc.py, genclasses.py)
```

**Structure Decision**: a top-level `toolkit/` shared by all builds, since the Linux port, the Android game builds
and the PC port all embed the same code; each platform contributes only a backend directory and its build glue.

## Complexity Tracking

No violations to justify.

## Prerequisites outside this feature

- The Linux port's patch fix (`credits_overlay.cpp.patch` no longer applies on `main`); in the prototype worktree.
- The Linux x86-64 build (README: `arch64define.h` and `Pools.h` test `__aarch64__`): its own spec.
- The PC port: its own spec; joins this feature's tests when it plays.
