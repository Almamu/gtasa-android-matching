---

description: "Task list for the Embedded Mod Toolkit"
---

# Tasks: Embedded Mod Toolkit

**Input**: Design documents from `/specs/001-embedded-mod-toolkit/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/](contracts/), [quickstart.md](quickstart.md)

**Tests**: requested by the spec (FR-023, FR-024, every story's Independent Test). Test mods and host tests are
written before the code they check, and must fail first.

**Organization**: tasks are grouped by user story so each story can be built and checked on its own.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: can run in parallel (different files, no dependency on an unfinished task)
- **[Story]**: the user story the task belongs to (US1…US7)

## Rules for every task

- **Never edit `src/`, `config/` or the matching build's rules** (Principle II). After each task that touches the
  build, `direnv exec . make` and `direnv exec . make ARCH=arm64` must still print "identical to the original", and
  `git diff origin/main -- src config` must be empty.
- **Names of game things** come from `src/` and the DWARF (`tools/locals.py`, `llvm-dwarfdump`), never from outside
  projects or memory (Principle IV). A game function behind an interface function that isn't confirmed this way is
  marked **unconfirmed** in a comment and in `contracts/mod-abi.md`.
- **WAMR is untrusted vendored code**: build it with our own rules; never run its CMake scripts or build scripts.
- **No game files** in commits (`git add` explicit paths; `lib` is an untracked symlink in worktrees).
- The prototype lives in the worktree `.claude/worktrees/agent-a2750ed9297799737` (branch
  `worktree-agent-a2750ed9297799737`), under `port/linux/toolkit/` and `thirdparty/wamr/`: "the prototype" below.

## Path Conventions

`toolkit/` at the repository root ([plan.md](plan.md) "Project Structure"): `core/`, `api/`, `hooks.csv`, `gen/`,
`backend/{android,linux,windows}/`, `host/`, `sdk/`. Ports in `port/linux/` (and later `port/windows/`).

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: the tree, the vendored runtime and a Linux port that builds on `main`.

- [X] T001 Fix the Linux port's patch that no longer applies on `main`: copy the prototype's regenerated
  `port/linux/patches/Code/Renderer/credits_overlay.cpp.patch` and check `cmake -S port/linux -B build/linux -G
  Ninja && ninja -C build/linux` builds with `nix-shell port/linux/shell.nix`. Lands as its own PR first (plan.md
  "Prerequisites").
- [X] T002 Vendor WAMR 2.4.5 into `thirdparty/wamr/` from the prototype (82 files: `core/iwasm/{common,interpreter,
  include}`, `core/shared/{utils,mem-alloc,platform/{android,linux,windows,include,common}}`, the `invokeNative_*`
  shims of [research.md](research.md) R2's table) with `thirdparty/wamr/VENDOR.md` (upstream URL, tag
  `WAMR-2.4.5`, tarball sha256 `1ab09d51099f276ca4a1d6629f6b589aab2bd0caa01445e05031a4bed22c199b`, the file list,
  "unmodified").
- [X] T003 Add WAMR to `tools/vendor-thirdparty.sh` so `tools/vendor-thirdparty.sh` re-creates `thirdparty/wamr/`
  from the tarball (sha256 checked) and diffs it with the committed copy; document it in `docs/third-party.md`
  "Vendored copies" as not part of the game and not counted in progress.
- [X] T004 Create the toolkit tree: `toolkit/{core,api,gen,backend/android,backend/linux,backend/windows,host,sdk/
  examples,sdk/tests}/` and `toolkit/README.md` (what the toolkit is, the six game builds, link to
  `docs/modding.md` and this spec). Extend `tools/format.sh` (and so `verify / format`) to `toolkit/`'s hand-written
  C and C++ (not `build/` output or `thirdparty/wamr/`); the CI half goes with T081's rule-file PR.
- [X] T005 [P] Write `toolkit/wamr_config.h`: the one WAMR configuration for every platform ([research.md](research.md)
  R2): `WASM_ENABLE_INTERP=1`, `WASM_ENABLE_FAST_INTERP=1`, `WASM_ENABLE_INSTRUCTION_METERING=1`,
  `WASM_ENABLE_LOAD_CUSTOM_SECTION=1`, `WASM_ENABLE_BULK_MEMORY=1`, `WASM_ENABLE_REF_TYPES=1`, and 0 for WASI,
  libc-builtin, threads, SIMD, AOT, JIT, multi-module. Include a comment listing each flag's reason.
- [X] T006 [P] Write `toolkit/wamr.cmake` and `toolkit/wamr.mk`: WAMR's source list (from the prototype's
  `toolkit.cmake`) and the per-platform choice of platform directory and native-call shim from R2's table, as a CMake
  include (ports) and a Make fragment (Android `make game`), both reading the same `toolkit/wamr-sources.txt`.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: the runtime core, the ABI header, the SDK build and the host test program that every story uses.

**⚠️ CRITICAL**: no user story work can begin until this phase is complete.

- [X] T007 Write `toolkit/sdk/gta_mod.h`, the mod side of [contracts/mod-abi.md](contracts/mod-abi.md): `GTA_IMPORT`
  macro (`__attribute__((import_module("gta"), import_name(...)))`), `GTA_EXPORT`, the result codes (`0` ok, `-1`
  invalid handle, `-2` bad argument, `-3` not permitted, `-4` limit reached, `-5` would block, `-6` not found, `-7`
  no space), `GTA_API_VERSION 1`, fixed-width types only (`int32_t`, `float`), every version-1 import as a
  declaration, and every export a mod may define (`on_init`, `on_frame`, one per event: `on_render`, `on_new_game`,
  `on_net_resolved`, `on_net_connected`, `on_net_incoming`, `on_net_closed`) with its fixed
  signature. The class-member imports and the C++ handle classes (`gta_mod.hpp`) are generated into it by
  `genclasses.py` (T036). Start from the prototype's `port/linux/toolkit/sdk/gta_mod.h`.
- [X] T008 Write `toolkit/sdk/mkmanifest.py`: reads a mod's `mod.toml`-style text (`id`, `name`, `version`,
  `api_version`, `permissions`, `replaces = hook:optional|required`, `observes`) and writes the `gta.manifest`
  custom section bytes of [contracts/manifest.md](contracts/manifest.md) (magic `0x444F4D47`, format `1`,
  little-endian, `str` = u16 length + UTF-8). Enforce: id "1–32 chars `[a-z0-9_-]`", name "≤ 64 UTF-8 bytes",
  version "≤ 16", permission bits other than bit 0 refused.
- [X] T009 Write `toolkit/sdk/build-mods.sh` and `toolkit/sdk/shell.nix` (from the prototype): compile every
  `toolkit/sdk/{examples,tests}/<name>/` with clang ≥ 21 `--target=wasm32 -nostdlib -O2` and the pinned features
  of R11 (`-mcpu=mvp -mmutable-globals -msign-ext -mnontrapping-fptoint -mbulk-memory -mmultivalue
  -mreference-types`), link with `wasm-ld --no-entry --strip-all` (exports only what `GTA_EXPORT` marks, so a mod's helpers stay
  internal), append the manifest section (`mkmanifest.py`), then package `<name>.gtamod` (`mkpackage.py`: a stored
  zip of `mod.wasm` and `data/`, entries sorted, every timestamp 1980-01-01, so the file is reproducible) into `build/mods/{examples,tests}/`.
- [X] T010 Check R11: compare clang 21's `-mcpu=generic` feature list with the pinned set and record the result in
  [research.md](research.md) R11 (replace its **unconfirmed** note).
- [X] T011 Write `toolkit/core/runtime.h` / `toolkit/core/runtime.cpp` from the prototype's `runtime.cpp`: one WAMR
  runtime per game (`wasm_runtime_full_init` with the system allocator), load a module from a byte buffer,
  instantiate it with a fixed stack (64 KiB) and heap (0: mods use their own memory), look up exports, call one with
  `wasm_runtime_call_wasm` and turn a trap into a `ModFault` result with WAMR's exception text.
- [X] T012 Write `toolkit/core/mod.h` / `toolkit/core/mod.cpp`: the mod instance of [data-model.md](data-model.md)
  (id, name, version, api_version, permissions, load order, state `found`/`refused`/`loaded`/`running`/`disabled`,
  won hooks, budgets, log rate) and the transition functions `refuse(reason)` and `disable(reason)`, each logging
  `<id>: refused|disabled: <reason>` exactly once.
- [X] T013 [P] Write `toolkit/core/log.cpp`: `toolkit_log(mod, text)` that prefixes the mod id and sends the line to
  the backend; per-mod rate limit (default 20 lines per second, burst 100; over the limit, one `<id>: log
  suppressed (N lines)` line per second) (FR-010).
- [X] T014 [P] Write `toolkit/backend/backend.h`: the per-platform interface (log line, user-area path, monotonic
  milliseconds, sockets later in US6), and `toolkit/backend/linux/backend_linux.cpp` (stderr and the port's log, the
  port's user directory). Start from the prototype's `backend.h`.
- [X] T015 [P] Write `toolkit/core/manifest.cpp`: parse the `gta.manifest` custom section
  (`wasm_runtime_get_custom_section`) against [contracts/manifest.md](contracts/manifest.md): exactly one section,
  no trailing bytes, no unknown permission bits, the data-model constraints (id "1–32 chars `[a-z0-9_-]`", name
  "≤ 64 UTF-8 bytes", version "≤ 16"). Any failure refuses the mod with the field and reason.
- [X] T016 Write `toolkit/hooks.csv` (kind `observe`, `replaceable`, `event` or `internal`; columns: `id,symbol,kind,linux_i686,
  linux_x86_64,android_armv7,android_arm64,windows_x86,windows_x86_64,args,result`, `args` space-separated; mechanism per platform `wrap`,
  `patch` or empty) with the two rows of [contracts/hooks.md](contracts/hooks.md): `game.init`
  (`_ZN5CGame25InitialiseCoreDataAfterRWEv`) and `game.process` (`_ZN5CGame7ProcessEv`), both `observe`, `wrap` on
  Linux i686 (the prototype's check; the Android columns are filled by T066 once checked there). Signatures follow [contracts/hooks.md](contracts/hooks.md) "Arguments": a pointer to a pool
  object (ped, vehicle, object, `this` included) is written `ped`/`vehicle`/`object` and passed as a handle; scalars as
  `i32`/`f32`; any other pointer type makes `genhooks.py` refuse the row.
- [X] T017 Write `toolkit/gen/genhooks.py`: from `toolkit/hooks.csv`, generate `build/toolkit/hooks.gen.cpp` (one
  `__wrap_<symbol>` per wrapped hook, calling `__real_<symbol>`, and one `toolkit_hook_<id>` per patched hook; each
  runs observers' `before` in load order → the winner's replacement or the original → observers' `after` in load
  order, R4; `event` rows call each running mod's event export in load order), converting each pointer argument to
  its handle on the way in and a returned handle back to the object (validated; an invalid one makes the
  replacement count as failed, T049) on the way out, `build/toolkit/hooks.gen.h` (hook ids as an enum, the table of names) and per-platform link flags
  (`build/toolkit/<platform>.wrapflags`, one `-Wl,--wrap=<symbol>` per row).
- [X] T018 Write `tools/wrapcheck.py BUILD_OBJECTS... --symbol MANGLED`: list every relocation that calls the symbol
  from inside its own object (a same-object call `--wrap` misses) across the given objects; the game build runs it before its link over
  every object (`toolkit/toolkit.cmake`, objects passed as `@list`) and stops on any (the objects don't exist yet when
  `genhooks.py` runs). Check it reports `FrontendIdle`'s call in `Main.cpp` (the
  prototype's finding).
- [X] T019 (after T020) Write `toolkit/host/mods_host.cpp` from the prototype: a host program linking the toolkit with the game
  stubbed (`toolkit/host/game_stub.cpp`: a fake pool of 4 peds and 4 vehicles, a fake player, a frame counter; packages are read by the toolkit's own reader,
  the same code as in the game, and files through the POSIX backend in a temporary user area), usage
  `mods_host run DIR FRAMES`; each stub frame fires `game.process`, then `event.render` (the stub's text drawing
  records each `draw_text` call), and after `GTASA_MODS_TEST_MENU_FRAMES` frames (default 60, as T029) it fires
  `event.new_game` once, so host runs see the same callbacks in the same order as the game's test mode; prints each mod's state transitions, exits 0 when every test mod's expectation (its
  `expect` file, T020) is met; and `toolkit/host/CMakeLists.txt` with CTest targets.
- [X] T020 Write the test mod expectation format, `toolkit/sdk/tests/README.md`: each test mod directory has
  `expect` with one line, `loaded`, `refused: <reason prefix>` or `disabled: <reason prefix>`, plus optional
  `log: <text>` lines the run must print; `mods_host` and the game's test mode (T029) both check it.
- [X] T021 Add `port/linux` integration: `GTASA_MODS` option in `port/linux/CMakeLists.txt` including
  `toolkit/toolkit.cmake` (toolkit core, `toolkit/backend/linux`, WAMR via `toolkit/wamr.cmake`, generated hooks,
  `--wrap` flags from `build/toolkit/linux_i686.wrapflags`); with `-DGTASA_MODS=OFF` the executable must be
  byte-identical to a build without the toolkit (check with `cmp`).

**Checkpoint**: `mods_host` loads the prototype's `hello` mod from `build/mods/examples/`, and the Linux port builds
with and without `GTASA_MODS`.

---

## Phase 3: User Story 1 - A player runs a mod on any platform (Priority: P1) 🎯 MVP

**Goal**: a mod file in the mods folder loads at startup, runs `on_init` and `on_frame`, reads game state through
handles, changes it through validated calls and reads its own package's data, the same way on every build.

**Independent Test**: `hello.gtamod` and `us1_state.gtamod`, byte for byte, in `mods_host` and in the Linux i686
game with `GTASA_MODS_TEST=newgame`: the same log lines (game floats within tolerance, R14).

### Tests for User Story 1 ⚠️

- [X] T022 [P] [US1] Example mod `toolkit/sdk/examples/hello/` (`hello.c`, `mod.toml`): logs `hello: loaded` in
  `on_init`, and every 300 frames the frame counter and the player's health; `expect`: `loaded`.
- [X] T023 [P] [US1] Test mod `toolkit/sdk/tests/us1_state/` (C++, through the `gta::` handle classes): gets the
  player's ped, reads its position and vehicle, sets its health to 50 and reads it back, creates a vehicle 5 m in
  front of the player and removes it, adds 100 to the player's money; logs each result; `expect` lists the log
  lines. Also calls one base-class member through a vehicle handle, and the toolkit's `peds_near` around the player.
- [X] T024 [P] [US1] Test mod `toolkit/sdk/tests/us1_pkgdata/` with `data/text/greeting.txt`: opens
  `pkg:text/greeting.txt` and logs its size and contents; `expect` lists them.
- [X] T025 [P] [US1] Test mod `toolkit/sdk/tests/us1_stale_handle/`: creates a vehicle, removes it, then calls
  the vehicle class's health and position members on the old handle and passes a ped handle to a vehicle-only member;
  `expect`: each returns `-1` (spec edge case: stale handles), and a setter given an out-of-range value returns `-2`.

- [X] T026 [P] [US1] Test mod `toolkit/sdk/tests/us1_new_game/`: exports `on_new_game`, logs `new game` and the
  player ped's handle validity from it; `expect`: the line once (the test mode starts one new game).
- [X] T027 [P] [US1] Test mod `toolkit/sdk/tests/us1_draw/`: exports `on_render`, which calls `draw_text(0.1, 0.1,
  0.05, 0xFFFFFFFF, "us1_draw", 8)` every frame (while the title menu shows and in the game) and 65 times in one
  frame; also calls `draw_text` once from `on_init`, `on_frame` and `on_new_game`; logs each result once; `expect`:
  `0` from `on_render` on the title menu and in the game, `-4` for the 65th call, `-3` from every other callback. In
  `mods_host`, the stub's record of drawn text (T032) shows the last frame's lines (`host: drawn: us1_draw`). That
  the text shows on screen in the game is **unconfirmed** (runs are headless): check with a windowed run.

### Implementation for User Story 1

- [X] T028 [US1] Write `toolkit/core/loader.cpp`: find `*.wasm` and `*.gtamod` in `mods/` under the user area
  ([contracts/package.md](contracts/package.md)), or in the folder `GTASA_MODS_DIR` names when it is set (tests and
  development; `order.cfg` and `permissions.cfg` are then read from that folder, data areas stay in the user area), order them by `mods/order.cfg` (one mod id per line) then file
  name bytewise ascending, read each, open `.gtamod` files with the toolkit's package reader (`toolkit/core/package.cpp`: the
  game's `ZIPFile` isn't safe on untrusted files, research R5), take `mod.wasm`, refuse other root entries,
  then manifest (T015) → instantiate → `on_init`; log `mods: none found` for an empty or missing folder and one line
  per mod (FR-006). Check whether the game's zip reader handles stored entries only (R5's **unconfirmed** note) and
  record the answer in research.md.
- [X] T029 [US1] Write `toolkit/core/testmode.cpp`: `GTASA_MODS_TEST=newgame` starts a new game after mods load, the
  way the title menu's start item does (find the function it calls in `src/Code/FrontEnd/` through the DWARF and the
  menu's handler; record it in research.md R12), after letting the title menu render `GTASA_MODS_TEST_MENU_FRAMES`
  frames (default 60) so `on_render` runs there too, then runs `GTASA_MODS_TEST_FRAMES` frames (default 900), checks each
  mod's `expect` (T020) and exits with 0 or 1, printing one verdict line per mod. Only compiled when
  `GTASA_MODS` is on.
- [X] T030 [US1] Write `toolkit/core/hooks.cpp`: registration of each mod's `hook_<id>_before`/`_after` exports
  for the hooks its manifest `observes` (export names spell the hook id with `_` for `.`, contracts/mod-abi.md), the `on_frame` call after `game.process` and `on_init` after `game.init`,
  and each event export a mod defines (contracts/mod-abi.md "Exports"), called from the generated wrappers (T017).
  An export with the wrong signature refuses the mod at load (name the export).
- [X] T031 [US1] Add the `event.new_game` and `event.render` hook points: find the new-game function (the one
  T029 calls) and the frame's last 2D drawing step (after the HUD and menus) in `src/` by their DWARF names, check with
  `tools/wrapcheck.py` that `--wrap` reaches every caller on Linux i686 (else write a configure-time patch under
  `port/linux/patches/` calling `toolkit_hook_<id>`), add both rows to `toolkit/hooks.csv` and
  [contracts/hooks.md](contracts/hooks.md); `event.render` calls each mod's `on_render` after the original returns, so mod text is on top,
  then draws the toolkit's notices.
- [X] T032 [US1] Write `toolkit/api/api_draw.cpp`: `draw_text(x, y, size, rgba, ptr, len)` and `screen_aspect()` of
  [contracts/mod-abi.md](contracts/mod-abi.md) "Drawing": draws at once while the toolkit is inside a mod's `on_render`
  (`-3` from any other callback, `-4` past 64 calls per `on_render`), fractions of the screen's height
  converted to the game's screen coordinates, the game's own font and text-drawing functions (names from `src/`'s
  DWARF, each marked **unconfirmed** until checked), non-ASCII bytes drawn as `?`. In `game_stub.cpp`, record the calls
  so host tests can check them.
- [X] T033 [P] [US1] Write `toolkit/core/handles.h` / `toolkit/core/handles.cpp`: resolve a handle to a ped,
  vehicle or object through the game's pools, and check it against the class a member needs (the object's class or
  one of its bases, from the DWARF's inheritance) (`CPools::GetPed`, `GetVehicle`, `GetObject` and their `Get*Ref`
  counterparts in `src/Code/Core/Pools.h`): check the slot index is below the pool's size before the pool's own
  reference-byte check (prototype finding: `CPool::GetAt` only checks the byte), and the type matches; `-1` means
  none ([data-model.md](data-model.md) "Handle").
- [X] T034 [P] [US1] Write `toolkit/api/api_log_time.cpp`: `log(ptr, len)`, `frame_counter()`, `time_ms()` (game
  time from `CTimer`, names from `src/Code/Core/Timer.h`), with every pointer range checked against the mod's
  memory (`wasm_runtime_validate_app_addr`), `-2` on failure.
- [X] T035 [US1] Write `toolkit/api/classes.csv` (columns: `class,member,kind,signature,check,version`; kind
  `method`, `field.get`, `field.set` or `function` for a free function; signature in hook-argument types: `ped`,
  `vehicle`, `object`, `i32`, `f32`, `vec3` out-pointer) with version 1's members (research R17): the player's ped,
  a ped's health, position and vehicle, a vehicle's health and position, creating a vehicle the way the scripts do
  (model must be a loaded vehicle model id, else `-2`), removing one (the player's current vehicle refused, `-3`),
  the player's money. The peds near a point are a toolkit helper instead (maintainer decision: part of the toolkit,
  apart from the game's code), `peds_near` in `toolkit/api/api_world.cpp`, with an example mod,
  `toolkit/sdk/examples/peds_near/`. Every class, member and function name from `src/` and the DWARF
  (`llvm-dwarfdump --name=<Class> --show-children`), each check written down (a health setter's range comes from how
  the game itself clamps it, else **unconfirmed**); members reachable through a base class listed under the base.
- [X] T036 [US1] Write `toolkit/gen/genclasses.py`: from `classes.csv`, generate `build/toolkit/classes.gen.cpp`
  (one native per row, named `<Class>::<member>` or `<Class>::<field>.get`/`.set` in module `gta`: resolve and
  type-check the handle (T033), check every argument and pointer range, call the member through `src/`'s headers,
  convert results; `-1` / `-1.0` for invalid handles, `-2` for failed checks), the C declarations
  (`gta_<Class>_<member>`) and C++ classes (`gta::<Class>` wrapping a handle, one per pool, inherited members
  flattened in)
  into `toolkit/sdk/gta_mod.h` / `gta_mod.hpp`, and the classes' reference table `build/toolkit/classes-api.md`
  (included in `docs/modding-api.md` by T053). Refuse a row whose
  type has no conversion.
- [X] T037 [US1] Write `toolkit/api/api_files_pkg.cpp` and `toolkit/core/paths.cpp`: `file_open(0, path, len,
  mode)` for `pkg:` (read only; mode other than read is `-3`), `file_read`, `file_size`, `file_seek`,
  `file_close` on the entries of the mod's package (`toolkit/core/package.h`); paths follow [contracts/package.md](contracts/package.md)
  "Path rules": "ASCII letters, digits, `_ - . /`; `/` separators; relative; no empty, `.` or `..` components; no
  component ending in `.`; at most 128 bytes. Compared case-insensitively, stored lowercase." Anything else `-2`. The
  `game` and `data` areas return `-3` until T059; open files are closed when the mod is disabled.
- [X] T038 [US1] Register every version-1 import in `toolkit/api/registry.cpp` (`wasm_runtime_register_natives`
  under module `gta`, signatures as in `gta_mod.h`), the hand-written ones and `classes.gen.cpp`'s, one table so
  `mods_host` and the game share it. Every `(ptr, len)` and out-pointer argument of every import (logging, files,
  network, drawing, classes) is checked against the mod's memory by one helper, `ModRange` (registry.h: the
  memory's size, not `wasm_runtime_validate_app_addr`, which traps the mod instead of returning `-2`), before the
  native body touches it; the generated class imports call it too; `mods_host`'s stub provides the classes' members for its fake objects.
- [X] T039 [US1] Run T022–T025, T026 and T027 in `mods_host` and in the Linux i686 game (quickstart.md steps 2–3) and add both as
  CTest targets (`toolkit/host/CMakeLists.txt`, `port/linux/CMakeLists.txt`'s `mods-test` target, which needs the
  player's game data path in `GTASA_DATA` and skips with a message without it). Also run both with an empty mods
  folder (FR-005): the log says `mods: none found`, nothing is drawn, the user area gains no files, and the game
  runs as without the toolkit.

**Checkpoint**: Story 1 works on Linux i686 and in the host program; the Android half follows in US5.

---

## Phase 4: User Story 2 - A broken mod never takes the game down (Priority: P1)

**Goal**: invalid, incompatible, crashing, out-of-bounds and endless mods are refused or disabled alone, with a
reason; replacements that conflict are resolved at load (FR-034–FR-036).

**Independent Test**: `mods_host run build/mods/tests` and the Linux game's test mode with every broken mod plus
`hello`: each broken one reported as its `expect` says, `hello` keeps logging, exit 0.

### Tests for User Story 2 ⚠️

- [X] T040 [P] [US2] Test files `toolkit/sdk/tests/bad_garbage/` (random bytes named `.wasm`), `bad_zip/` (a
  `.gtamod` that isn't a zip), `bad_extra_root/` (a package with a root entry besides `mod.wasm`), each with
  `expect: refused: ...`. `build-mods.sh` copies raw test files from a `raw/` subdirectory as they are.
- [X] T041 [P] [US2] Test mods `toolkit/sdk/tests/bad_import/` (imports `gta.no_such_function`), `bad_api/`
  (`api_version = 99`), `bad_feature/` (built with `-msimd128`), `bad_manifest/` (two manifest sections),
  and the pair `toolkit/sdk/tests/sets/dup/{dup_a,dup_b}/` (the same id: `dup_a` `loaded`, `dup_b`
  `refused: duplicate id`), each with its `expect`; start from the prototype's
  `bad_import.c`.
- [X] T042 [P] [US2] Test mods `toolkit/sdk/tests/trap_init/` (unreachable in `on_init`), `trap_frame/` (traps
  after 10 frames, from the prototype's `trap.c`), `oob/` (reads past its memory, from `log_oob.c`), `loop_frame/`
  (endless loop in `on_frame` after 5 frames), `log_flood/` (logs 10,000 lines a frame), `init_fail/` (`on_init`
  returns 1); `expect`: `disabled: ...`, or for `log_flood` `loaded` with a `log suppressed` line.
- [X] T043 [P] [US2] Test sets for conflicts on the replaceable test hook (T047), each its own folder under
  `toolkit/sdk/tests/sets/` with its own mods, `order.cfg` and `expect` files, so no case changes another's load
  order: `conf_optional/` (`conf_a`/`conf_b`, both `optional`: `conf_a` wins, `conf_b` loads without it),
  `conf_required/` (`conf_c`/`conf_d`, `conf_d` `required`: refused), `conf_order/` (`conf_a`, `conf_e` and an
  `order.cfg` naming `conf_e` first: `conf_e` wins), `conf_observe/` (`conf_a` and `obs_a`, which observes the same
  hook: both load, no conflict) (SC-010). `build-mods.sh` builds each set into `build/mods/sets/<set>/`.

### Implementation for User Story 2

- [X] T044 [US2] Load-time validation in `toolkit/core/loader.cpp`: refuse before any mod code runs (FR-008) when
  the module fails to load, imports anything not in the registry (name the missing function), uses features outside
  R11's set (check the module's opcodes and sections at load; name the feature), `api_version` is above the game's
  (say both versions), or its id duplicates an earlier mod (spec edge case: "both reported, only the first loaded").
- [X] T045 [US2] Runtime faults in `toolkit/core/runtime.cpp` and `mod.cpp`: any trap, out-of-bounds access or
  non-zero `on_init` result disables that mod for the session (`disable(reason)` with WAMR's exception text); the
  disabled mod's exports are never called again and its files and connections are closed (FR-009, FR-032).
- [X] T046 [US2] Instruction budgets in `toolkit/core/budget.cpp`: `wasm_runtime_set_instruction_count_limit` before
  each callback; soft limit logged once per 300 frames, hard limit terminates the call and disables the mod (R6).
  Measured the test and example mods in `mods_host`; the limits were set from time, not 10x the largest call (which
  would be far too tight): research.md R6 has the numbers. **Off for now** (maintainer decision): `GTASA_MODS_BUDGETS=0` by default, the
  endless-loop test parked in `toolkit/sdk/tests/.off/`.
- [X] T047 [US2] Choose the first replaceable hook: a game function with one clear meaning a mod would replace,
  every caller in another object on every ld.bfd build (`tools/wrapcheck.py`), named from the DWARF. Add its row to
  `toolkit/hooks.csv` and [contracts/hooks.md](contracts/hooks.md) with its signature, and a host-stub version in
  `game_stub.cpp`.
- [X] T048 [US2] Conflict resolution in `toolkit/core/conflicts.cpp`, before any `on_init`: for each replaceable
  hook claimed by several manifests, the winner is the first in load order unless `mods/order.cfg` names another;
  losers with `optional` load without it, with `required` are refused as a whole; one log line per conflict naming
  every mod involved, the hook id and the winner (FR-034, FR-035); observers never conflict (FR-036). A hook a
  manifest replaces that isn't `replaceable` refuses the mod (contracts/manifest.md "Rules").
- [X] T049 [US2] Replacement calls in the generated wrapper (T017) and `toolkit/core/hooks.cpp`: the winner's
  `hook_<id>` export runs in place of the original; if it traps, the mod is disabled and the original runs for that
  call and every later one.
- [X] T050 [US2] Run T040–T042 in `mods_host` and the Linux game, then each set of `build/mods/sets/` (T041's
  `dup`, T043's conflict sets) as a run of its own; every `expect` met; add each run to the CTest targets.

**Checkpoint**: Stories 1 and 2 together are the MVP: safe mods on Linux i686 and the host program.

---

## Phase 5: User Story 3 - A modder writes and tests a mod once (Priority: P2)

**Goal**: a development kit and guide take a newcomer to a running mod in under 30 minutes (SC-005); older mods keep
working (SC-006).

**Independent Test**: someone who hasn't seen the toolkit follows `docs/modding.md` to a mod that logs the player's
health on Linux, and the file then runs unchanged in the other builds.

### Tests for User Story 3 ⚠️

- [X] T051 [P] [US3] Archive folder `toolkit/sdk/tests/archive/v1/`: the built `.gtamod` files of the version-1
  test mods, committed as binaries (they are ours, not game files), with `README.md` saying they must never be
  rebuilt; `mods_host` runs them on every change (SC-006).

### Implementation for User Story 3

- [X] T052 [US3] Write `docs/modding.md` for modders: install the SDK (`toolkit/sdk/shell.nix`), the `mod.toml`
  fields with their limits (id "1–32 chars `[a-z0-9_-]`", name "≤ 64 UTF-8 bytes", version "≤ 16"), the exports and
  imports (link to `contracts/mod-abi.md`, then to a generated reference, T053), file areas and path rules, network
  and permissions, the allowed WebAssembly features (FR-022), budgets, the hook points, testing in `mods_host`, a
  worked example from empty folder to `hello`. Then a newcomer trial (SC-005): someone who hasn't seen the toolkit
  follows the guide to a mod that logs the player's health; record the time and every place they got stuck, and fix
  the guide until a trial takes under 30 minutes. The guide is written; the newcomer trial needs a person who hasn't seen the toolkit:
  **not done yet**.
- [X] T053 [P] [US3] Generate `docs/modding-api.md` with `toolkit/gen/genapidoc.py`, its only writer: the
  hand-written imports and exports from `toolkit/sdk/gta_mod.h`'s doc comments (each function's version, arguments,
  results, error codes), then the game classes' table that T036's `genclasses.py` writes to
  `build/toolkit/classes-api.md`, so the guide and the header can't drift.
- [X] T054 [P] [US3] Add a minimal template `toolkit/sdk/template/` (`mod.toml`, `main.c` with empty `on_init`
  and `on_frame`) that `build-mods.sh --mod DIR` builds on its own outside the repository tree.
- [X] T055 [US3] Make the interface-version refusal say "needs interface N, this game has M" (spec Story 3,
  scenario 3) and check it with `bad_api` (T041).

---

## Phase 6: User Story 4 - A mod keeps its own files and settings (Priority: P2)

**Goal**: mods read their package and the game's data, keep files in their own data area with a quota, and nothing
else (FR-025–FR-028).

**Independent Test**: `us4_files` run twice in a row (settings survive), and `us4_escape`'s attempts all refused,
in `mods_host` and the Linux game.

### Tests for User Story 4 ⚠️

- [X] T056 [P] [US4] Test mod `toolkit/sdk/tests/us4_files/`: reads `game:data/default.dat`'s first line (a game
  data file every build has; confirm the path in the port's data and the APK), writes `data:settings.txt` with a run
  counter, reads it back; `expect` asks for the counter to grow between two runs (the runner runs it twice).
- [X] T057 [P] [US4] Test mod `toolkit/sdk/tests/us4_escape/`: tries `/etc/passwd`, `../x`, `a/../../x`, `C:x`,
  `a\\b`, `x.`, `a//b`, a 129-byte path, `data:../other/x`, a non-ASCII name, `pkg:` write, `game:` write, a `file_read` into a buffer past the end of its memory; each must
  return `-2` or `-3` (SC-008); then `DATA.TXT` and `data.txt` must name the same file.
- [X] T058 [P] [US4] Test mod `toolkit/sdk/tests/us4_quota/`: writes until `-7`, opens files until `-4`; `expect`
  lists both and that the mod stays loaded.

### Implementation for User Story 4

- [X] T059 [US4] Extend `toolkit/api/api_files.cpp` (renamed from `api_files_pkg.cpp`) with `game:` (read only,
  through `OS_FileOpen` with `OSFDA_Storage`, `src/OSWrapper/OS_BASE/OS/OSFile.h`, so Android's OBB and APK reads
  keep working) and `data:` (read/write through `OS_FileOpen` with `OSFDA_User` under `mods/<id>/`, created on first
  write), all through `toolkit/core/paths.cpp`'s rules; `file_write` for `data:` only.
- [X] T060 [US4] Quotas and limits in `toolkit/core/files.cpp`: data-area quota (default 16 MiB, `-7` past it,
  logged once), at most 16 open files per mod (`-4`), every file closed on disable and at exit.
- [X] T061 [US4] Run T056–T058 in `mods_host` (a temporary user area) and the Linux game; add to CTest.

---

## Phase 7: User Story 5 - A player installs the modding-enabled game on Android (Priority: P2)

**Goal**: `make game ARCH=armv7|arm64` and `tools/mkgame-apk.sh` turn the player's own APK into an installable
modding-enabled game (FR-019, FR-020).

**Independent Test**: quickstart.md step 4 in the emulator for both ABIs (`tools/android-emu.sh`): `hello: loaded`
and the test set's verdict lines; real devices before a release.

### Implementation for User Story 5

- [X] T062 [US5] Check the armv7 float ABI: `readelf -A lib/armeabi-v7a/libGTASA.so` (`Tag_ABI_VFP_args`); choose
  `invokeNative_arm.s` or `invokeNative_arm_vfp.s` in `toolkit/wamr.mk` and replace R2's **unconfirmed** note.
- [X] T063 [US5] Compile WAMR (with `toolkit/wamr_config.h`) and the toolkit with `tools/cc.sh --arch armv7` and
  `--arch arm64` (NDK r15c clang; `GTASA_CLANG=linux` is fine here, the game build doesn't need the Windows host's
  bytes): fix what doesn't compile in our build rules or `toolkit/` (never in `thirdparty/wamr/`, which stays
  unmodified; if a WAMR change is unavoidable it goes in `thirdparty/patches/wamr-*.patch` with `VENDOR.md`).
  Replace R3's **unconfirmed** note.
- [X] T064 [P] [US5] Write `toolkit/backend/android/backend_android.cpp`: log through the game's own log path
  (`OS_DebugOut` or what `src/OSWrapper` uses, from `src/`) and `__android_log_print` with tag `gtasa-mods`, the user
  area from the game's `OSFDA_User`, monotonic time.
- [X] T065 [US5] Add `make game ARCH=armv7|arm64` in a new `toolkit/game.mk` included by the `Makefile` (only that
  include line in the `Makefile`; `tools/configure.py` unchanged unless it must list objects, then a separate
  output file): link `build/game/<arch>/libGTASA.so` from the matching build's unit objects (`build/cc`,
  `build/arm64/cc`, the same pieces and third-party objects, in `config/units.csv` link order), the toolkit, WAMR
  and the generated hooks, with ld.bfd and `build/toolkit/android_<arch>.wrapflags`. Check `make` and
  `make ARCH=arm64` still say identical.
- [X] T066 [US5] Check every `wrap` hook on both Android builds with `tools/wrapcheck.py` over `build/cc` and
  `build/arm64/cc`, and fill the `android_armv7` and `android_arm64` columns of `toolkit/hooks.csv`.
- [X] T067 [US5] Write `tools/mkgame-apk.sh PLAYER_APK BUILD_DIR`: refuse an APK whose original `libGTASA.so`
  doesn't match the expected sha256 (v2.10), copy it to `build/game/`, replace `lib/armeabi-v7a/libGTASA.so` and
  `lib/arm64-v8a/libGTASA.so`, zipalign, sign with a key from `~/.config/gtasa-mods/key.jks` (generated on first run
  with `keytool`, never committed), write `build/game/gtasa-mods.apk`. Nothing is downloaded.
- [X] T068 [US5] Android test mode: `toolkit/core/testmode.cpp` reads `mods/test.cfg` in the user area (`newgame
  FRAMES`) when the environment variable isn't available; verdict lines go to logcat with tag `gtasa-mods`.
- [X] T069 [US5] Write the Android section of `docs/modding.md` for players: back up saves first (re-signing means
  uninstalling the store version, and Android deletes its data then), run `make game` and `mkgame-apk.sh`, install,
  copy the OBBs back, where the mods folder is, how to read the log; measure against SC-007 (15 minutes).
- [X] T070 [US5] Write `nix/android-emu.nix`: nixpkgs' `androidenv` with the emulator, platform tools and one x86-64
  system image of API 30 or later that has the ARM translation layer (research R15), Google's licence accepted
  there; same nixpkgs pin as `devenv.nix`.
- [X] T071 [US5] Write `tools/android-emu.sh --abi armeabi-v7a|arm64-v8a APK MODS_DIR`: create an AVD under
  `build/android-emu/` (once), boot it headless (`-no-window -no-audio -gpu swiftshader_indirect`, KVM; fail with a
  clear message without `/dev/kvm`), `adb install --abi <abi>`, push the player's OBBs from `data/oob/` (never
  copied into the repository), the mods and `mods/test.cfg` (T068), start the game, wait for the verdict lines in
  `adb logcat -s gtasa-mods`, print them, shut the emulator down and exit with the test mode's status.
- [X] T072 [US5] Check R15's unconfirmed points: both ABIs run through the translation layer and the game's renderer
  starts on SwiftShader; record the answers in research.md R15 (and, if an ABI needs a native ARM image, add it to
  `nix/android-emu.nix` and `tools/android-emu.sh`).
- [X] T073 [US5] Run quickstart.md step 4 and the test set locally with `tools/android-emu.sh` for both ABIs (the CI
  can't run Android: not a merge requirement, but a PR says whether it ran), and once with an empty mods folder as
  T039 does (FR-005); **Ran** 2026-11-09 in the emulator: armeabi-v7a and arm64-v8a, 23 test mods each, every
  verdict ok. Not yet on real devices (before a release); before a release, also on a real armv7
  and arm64 device; record the results.

---

## Phase 8: User Story 6 - A mod talks over the network (Priority: P3)

**Goal**: permitted mods connect, listen and exchange bytes without ever blocking the frame (FR-029–FR-032).

**Independent Test**: two game builds (the Linux game and `mods_host`, then two platforms) run `us6_echo`;
10,000 messages arrive intact and in order (SC-009); without permission every call returns `-3`.

### Tests for User Story 6 ⚠️

- [X] T074 [P] [US6] Test mods `toolkit/sdk/tests/us6_echo_server/` and `us6_echo_client/` (TCP and UDP, 10,000
  numbered messages, checks order and contents; port from `data:port.txt`) and `us6_denied/` (declares `network`,
  not granted: every call `-3`, stays loaded). **Done** as the set `toolkit/sdk/tests/sets/net_echo/` (both echo
  mods and their `permissions.cfg`; the address is `host port` in `net.txt`, from the data area or the package) and
  `toolkit/sdk/tests/us6_denied/`.

### Implementation for User Story 6

- [X] T075 [US6] Write `toolkit/core/permissions.cpp`: read `mods/permissions.cfg` (one line per grant,
  `<mod id> network`); a mod declaring `network` without a grant loads, gets `-3` from network calls, and the toolkit
  draws the notice of R10 every frame until the next start, at `event.render` after the mods' `on_render`, with T032's drawing
  (text: the mod's name, that it waits for network permission, and that a permitted mod can send and receive
  anything, anywhere: FR-030, FR-037).
- [ ] T076 [US6] Extend `toolkit/backend/backend.h` with non-blocking sockets and add them to
  `backend_linux.cpp`, `backend_android.cpp` (BSD sockets) and `toolkit/backend/windows/backend_windows.cpp`
  (Winsock; compiled once the PC port exists). **POSIX done** (`toolkit/backend/posix/net_posix.cpp`, one file for
  Linux, Android and `mods_host`); Winsock open until the PC port builds.
- [X] T077 [US6] Write `toolkit/core/net.cpp` and `toolkit/api/api_net.cpp`: `net_connect`, `net_listen`,
  `net_accept`, `net_send`, `net_recv`, `net_close` of [contracts/mod-abi.md](contracts/mod-abi.md); name lookup
  on one worker thread; results delivered once per frame before `on_frame` as the event exports `on_net_resolved`,
  `on_net_connected`, `on_net_incoming` and `on_net_closed` (contracts/mod-abi.md); every socket polled once per frame, `-5` when not
  ready; at most 8 connections per mod (`-4`); all closed when the mod is disabled or the game exits; connection
  states "resolving → connecting → open → closed (or failed, with reason)" ([data-model.md](data-model.md)).
- [X] T078 [US6] Measure frame times in the Linux game with `us6_echo_client` against an unreachable host and a
  stalled server: no frame longer than without the mod (FR-031); record in research.md R9.
- [X] T079 [US6] Run T074: `us6_echo_server` in `mods_host` and `us6_echo_client` in the Linux game (permissions
  granted in each user area), then the server in the Linux game and the client in the Android emulator
  (`tools/android-emu.sh`, the host's port forwarded with `adb reverse`; local only, as T074's Android half): 10,000
  messages each over TCP and UDP arrive intact and in order (SC-009); `us6_denied` gets `-3` everywhere. Add the
  host–Linux run to the CTest targets (`127.0.0.1`, a free port written to `data:port.txt`).

---

## Phase 9: User Story 7 - Maintainers check every change on every platform (Priority: P3)

**Goal**: changes run the matching checks and the test mods on every playable build before they merge.

**Independent Test**: a branch that breaks one platform's mod behaviour on purpose fails the checks, naming it.

### Implementation for User Story 7

- [ ] T080 [US7] Write `tools/mods-check.sh`: builds the SDK's mods, runs `mods_host`, the Linux game's test mode
  (when `GTASA_DATA` is set), builds `make game ARCH=armv7` and `ARCH=arm64` and `tools/mkgame-apk.sh`, runs
  `tools/android-emu.sh` for both ABIs when an emulator, the player's APK and OBBs and `/dev/kvm` are there (locally;
  otherwise it reports the Android runs as skipped, never as passed), compares each platform's verdict lines with the others and prints which platform
  differs; and `tools/mods-compare.py` for the comparison (float tolerances of R14).
- [ ] T081 [US7] Draft the CI change (a `mods` job in `.github/workflows/verify.yml` running `tools/mods-check.sh`
  for changes under `toolkit/`, `thirdparty/wamr/`, `port/`: the host tests, the Linux game and the `make game`
  builds; Android runs stay local) as a separate PR: rule files wait for the maintainer's review.

---

## Phase 10: Polish & Cross-Cutting Concerns

- [ ] T082 [P] Linux x86-64 game build (needs its own spec first, plan.md "Prerequisites"): once it builds, fill
  `linux_x86_64` in `toolkit/hooks.csv`, run the test set, add it to `tools/mods-check.sh`.
- [ ] T083 [P] Performance (SC-004): quickstart.md step 6 on Linux and one Android device; record frame times in
  research.md R1; under 1.02× with the examples. **Linux and the emulator measured** (R1: the toolkit 0.14–0.39% of a
  frame); a real Android device still to do.
- [X] T084 [P] `docs/roadmap.md`: add the toolkit as a milestone; `docs/source-layout.md`: the `toolkit/` tree and
  `make game` (not the matching build).
- [X] T085 Journal entry `docs/journal/<date -u>-toolkit.md` for each work session (done, learned, decided, next).
- [ ] T086 Propose the `CLAUDE.md` update (toolkit tree, `make game`, `tools/wrapcheck.py`, `tools/mkgame-apk.sh`,
  `tools/mods-check.sh` in the tools table) as its own PR for the maintainer's review.
- [ ] T087 Run [quickstart.md](quickstart.md) end to end on every playable build and check the matching builds once
  more (`make`, `make ARCH=arm64`, `git diff origin/main -- src config` empty).

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: T001 first (own PR); T002–T006 then.
- **Foundational (Phase 2)**: needs Setup; blocks every story.
- **US1 (Phase 3)**: needs Foundational.
- **US2 (Phase 4)**: needs US1's loader (T028), hooks (T030) and registry (T038).
- **US3 (Phase 5)**: needs US1 and US2 (the guide describes their behaviour); T051 needs every version-1 test mod.
- **US4 (Phase 6)**: needs US1's paths and `pkg:` (T037).
- **US5 (Phase 7)**: needs US1 (and US2 to be safe to hand to players); T062–T066 can start right after
  Foundational.
- **US6 (Phase 8)**: needs US1, US2 and US4 (`data:` holds its settings).
- **US7 (Phase 9)**: needs US1 and US2; gains platforms as US5 and T082 land.
- **Polish**: after the stories it touches.

### Within each story

Test mods first (they must fail), then core, then API, then the runs that check them.

### Parallel Opportunities

- T005 and T006; T013, T014 and T015.
- Every story's test mods (each its own directory).
- T033 and T034 in US1.
- US5's T062–T064, T070 and T071 alongside US1 and US2 (different files: the Android build, backend and emulator).
- US4 and US5 once US1 is done.

---

## Parallel Example: User Story 1

```text
Task: "T022 Example mod toolkit/sdk/examples/hello/"
Task: "T023 Test mod toolkit/sdk/tests/us1_state/"
Task: "T024 Test mod toolkit/sdk/tests/us1_pkgdata/"
Task: "T025 Test mod toolkit/sdk/tests/us1_stale_handle/"
Task: "T026 Test mod toolkit/sdk/tests/us1_new_game/"
Task: "T027 Test mod toolkit/sdk/tests/us1_draw/"
Task: "T033 toolkit/core/handles.cpp"
Task: "T034 toolkit/api/api_log_time.cpp"
```

---

## Implementation Strategy

### MVP first (Stories 1 and 2)

1. Phase 1 (T001 as its own PR), Phase 2.
2. US1: one mod in the Linux game and `mods_host`.
3. US2: broken mods can't hurt the game. **Stop and validate**: quickstart.md steps 0–3.

Both P1 stories are the MVP: Story 2 is what makes Story 1 safe to ship.

### Incremental delivery

1. MVP on Linux i686 → US5 brings Android (both architectures), which turns Story 1's "any platform" into three
   builds.
2. US3 (guide and archive) and US4 (files) → the first release modders can use.
3. US6 (network), US7 (CI), then Linux x86-64 and the PC port as they become playable.

### Notes

- Commit after each task or logical group. This feature's work has no GitHub issues (maintainer decision): PR titles
  name the task IDs instead of `#N:`, as the constitution's workflow allows (v1.5.0) (e.g. `toolkit T028–T030: loader and hooks`).
- Every PR states the matching builds are still identical and lists which platforms ran the test mods and which were
  skipped (Principle V).
