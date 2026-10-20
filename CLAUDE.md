# Notes for agents

Reverse engineering GTA: San Andreas for Android (v2.10). **Goal 1:** a byte-matching rebuild of
`lib/armeabi-v7a/libGTASA.so`. **Goal 2:** use that source to produce a PC build. Background in `README.md`.

## Read first

1. `docs/roadmap.md`: what's done, what's next.
2. The newest entry in `docs/journal.md` (newest first): what the last session did, learned and decided.
3. The reference docs as needed: `docs/toolchain.md` (compiler, flags), `docs/binaries.md` (what's in the binary),
   `docs/third-party.md` (bundled libraries), `docs/headers.md` (headers generated from DWARF),
   `docs/source-layout.md` (source tree, units, the original link), `docs/workflow.md` (chunks, issues, PRs),
   `docs/decompiling.md` (the playbook for decompiling a unit; the `decompile-unit` skill in `.claude/skills/`),
   `docs/progress-tracking.md` (how progress is measured).

## Where things stand

- **Compiler:** Android clang 5.0.300080 from **NDK r15c** (not r16b, which reports the same version string; the
  DWARF paths say `android-ndk-r15c`).
- **Flags are recovered** (`docs/toolchain.md#compile-flags`) and baked into `tools/cc.sh`. Game code and
  RenderWare use `-ffinite-math-only`, third-party libraries don't (`tools/cc.sh --lib`). C++ compiles get libc++'s
  include paths (`docs/toolchain.md`). Everything gets
  `-fno-math-errno` (unconfirmed for the libraries) and API 24's headers (`-D__ANDROID_API__=24`).
- **Matching so far:** zlib 1.1.3 75/75 functions, libjpeg 6b 186/189, and flag samples in `experiments/flags/`:
  `CGeneral` angle helpers, `CMatrix`/`CVector`, `CTaskSimpleNone` (vtables), RenderWare `RwBBox*` and OS wrapper
  mutexes/semaphores/files (47/49 game-side functions).
- **Headers from DWARF:** `tools/dwarf2h.py` generates them into `build/dwarf-headers/` (not committed); 99% compile
  on their own, all but one layout check passes, and template definitions are rebuilt from their instances (all 101
  instances match). Inline bodies and macros aren't in DWARF.
  **They're a reference for hand-curated source headers**, not the source headers themselves (user decision).
- **Source layout and build (decided):** the source tree mirrors the original; the build splits the original into one
  piece per original object and relinks everything, staying byte-identical while code is decompiled; a Makefile
  drives it. `config/units.csv` (from `tools/units.py`) lists the 734 objects in link order with their sources and
  code ranges. See `docs/source-layout.md`.
- **The relink is byte-identical, whole file:** `tools/split.py` writes the original as 715 ELF objects (one per
  original object, split into its original input sections, with its DWARF slices and symbols) and relinks them with
  ld.bfd into a `libGTASA.so` identical to the original, DWARF and `.symtab` included
  (`docs/source-layout.md#the-relink`). It needs the Windows NDK's `libgcc.a` (`tools/fetch-thirdparty.sh`).
- **The build:** `direnv exec . make` builds `build/libGTASA.so` (each unit from `src/<source>` if that exists, else
  from its piece) and compares it with the original (`docs/source-layout.md#the-build`).
- **Decompiled units (206):** the six `Code/Maths` units, `Collision/ColLine`, `Core/PtrList`,
  `Audio/AEStreamingDecoder`, `Control/bridge`, `Core/ps2keyboard`, `Renderer/rubbish`, `Renderer/color`,
  `Control/pedpath`, `Control/phones`, `Pipes/PC_PlantsMgr` and its overlay, `Ragdoll/BoneNode`, `Ragdoll/IKChain`,
  `Vehicles/cranes`, `Vehicles/QuadBike`, `Vehicles/Trailer`, `Vehicles/Transmission`, `Vehicles/VehicleAnimGroupData`, `Vehicles/WaterCreatures`,
  `Buildings/Building`, `Buildings/IplStore`, `Renderer/mblur`, `Renderer/streamingdebug`, `Renderer/2dEffect`,
  `Renderer/antennas`, `Renderer/birds`, `Renderer/skidmarks`, `Renderer/RealTimeShadow`, `Objects/BreakObject`/`DummyObject`/`HandObject`, `Interiors/InteriorOffice`/`InteriorInit_overlay`, the four `SaveLoad` units (`GenericGameStorage`,
  `GenericGameStorage_overlap`, `MemoryCardFileMgr`, `PCSave`), `Event/EventGroup`, `Event/EventSources`, `Event/EventCounter`,
  `Peds/CivilianPed`, `Peds/CopPed`, `Peds/DummyPed`, `Peds/EmergencyPed`, `Peds/Gangs`, `Core/accident`,
  `Core/animViewer`, `Core/Clock`, `Core/Crime`, `Core/Debug`, `Core/DebugBugVisualiser`, `Core/Directory`,
  `Core/Dummy`, `Core/Pools`, `Core/Profile`, `Core/QuadTree`, `Core/Range2D`, `Core/Range3D`, `Core/references`,
  `Core/General`, `Core/Globals`, `Core/inifile`, `Core/KeyGen`, `Core/LoadMonitor`, `Core/localisation`,
  `Core/MapStats`, `Core/ModelIndices`, `Core/obrstr`, `Core/Timer`, `Core/user`, `Core/VarConsole`,
  `VU/CustomGrassPipe/PlantSurfPropMgr`, `HASP4/CHasp`, `MSVC PC files/XboxHelper` (under `src/Code/`), the six
  `Code/Network` units, `IOP/cdstream/eecdstream_osw`, `jpeg/jpeg`, `RWMBR/SDK/os/mbr/osintf`, `RWMBR/SDK/world`
  `bamateri`/`bamatlst`/`bamesh`, the `RWMBR/SDK/world/pipe/p2/mbr` pipeline (`wrldpipe`, `opengllights`, the two
  `nodeOpenGL*AllInOne` nodes), `RWMBR/SDK/gl2toes2` `EmuBufferReading`/`EmuCustomShader`/`EmuDebug`,
  `skeleton/skeleton`, the three `Code/Bugstar` units, `Clothes/OctTree`, `Weapons/WeaponInfo`,
  `Audio/AudioEngineInit_overlay`, `Control/trafficlights`, `Renderer/fluff`, `RWMBR/SDK/plugin/uvanim`
  `rpuvanim`/`stdkey`, `OSWrapper/OALWin8/Soft/xaudio2`, `win/protCheck`, `win/osw_input`, `win/GameState`, `win/osw`, `win/event`, `Control/Route`, `Renderer/gridref`, `Renderer/lightning`, `Renderer/Lines`, `Renderer/glass`, `Renderer/windmodifiers`, `Renderer/zonecull`, `RwStuff` `NodeNamePlugin`/`PipelinePlugin`/`RwCam`/`MemoryMgr`/`TexturePool`/`TxdLoad`/`TxdStore`/`ClumpLoad`/`handy`/`lights`, `Animation` `AnimBlendAssocGroup`/`AnimBlendAssociation`/`AnimBlendClumpData`/`AnimBlendHierarchy`/`AnimBlendNode`/`AnimBlendSequence`, `Audio` `AEAudioChannel`/`AEAudioEntity`/`AEBankLoader`/`AEMP3Decoder`/`AEMP3TrackLoader`/`OALManagement`, `FrontEnd/Widget`, `FrontEnd/WidgetInfoFrame`, `FrontEnd/WidgetHorseResults`, `FrontEnd/WidgetList`, `FrontEnd/WidgetHelpText`, `FrontEnd` `WidgetMap`/`WidgetListText`/`WidgetPool`/`WidgetRacing`/`WidgetRaceResults`/`WidgetMissionTimers`/`WidgetListShop`, `FrontEnd` `WidgetRadar`/`WidgetRegion` and the `WidgetRegion` `ArcadeStick`/`BasketBallJump`/`ColorPicker`/`Flick`/`Gang`/`Move`/`PoolBallInHand`/`PoolEnglish`/`Response`/`Sprint`/`Steer`/`Look`/`Hydraulics`/`RhythmSelect`/`SwipeRadio` units, `FrontEnd` `WidgetReplay`/`WidgetRouletteSpin`/`WidgetSaveNotification`/`WidgetTapMeter`/`WidgetThumbCircle`/`WidgetSlider`, the `WidgetRegion` `SteeringSelection`/`TouchLayoutSelection` units, `FrontEnd` `WidgetVitalStats`/`WidgetWager`, and 22 `FrontEnd/WidgetButton*` units (with `WidgetButton` itself) (under `src/`; `Event/Events.cpp` is in `wip/`, 763 of 777
  functions matching, `Interiors/InteriorShop.cpp`, 9 of 10, and `RWMBR/SDK/world/pipe/p2/mbr/openglpipe.cpp`, 19
  of 20) build into the byte-identical library (compiled,
  then given their pieces' debug info by `tools/graft.py`; the pieces carry COMDAT groups, so inline copies are
  discarded as in the original). Header chunks:
  maths (#1) and RenderWare types (#2) done; the entity hierarchy (#3), core systems (#4), tasks and events (#5)
  and audio (#6) have all their inline bodies (the headers #5 pulled in only partly), most confirmed through reproduced
  users or out-of-line copies (`docs/headers.md`). Unit code written along the way waits in `wip/` (not built):
  `Code/Event/Events.cpp`, `Code/Audio/AESoundManager.cpp`, `Code/Control/roadblocks.cpp` (5 of 8), `Code/Renderer/worldscan.cpp` (2 of 3), `Code/RwStuff/VisibilityPlugins.cpp` (85 of 89), `Code/Renderer/weather.cpp` (13 of 17), `Code/Audio/AEAudioEnvironment.cpp` (3 of 6), `Code/FrontEnd/WidgetButtonAttack.cpp` (20 of 22), `Code/FrontEnd/WidgetPlayerInfo.cpp` (33 of 35), `Code/FrontEnd/WidgetRegionDriveHybrid.cpp` (24 of 25). Headers under `src/` are hand-written and partial.
- **Progress reporting:** `make report` writes `build/report.json` (`tools/report.py`). CI
  (`.github/workflows/build.yml`) builds `main`, compares and uploads it as the `armv7_report` artifact for
  decompilati.onl's GitHub App. CI fetches the APK from a password-protected copy at
  `gtasa.alma.mu` (secrets `APK_URL`, `APK_USER`, `APK_PASSWORD`). Waiting on the user: registering the project and
  installing the app (`docs/progress-tracking.md`).
- **Pull request CI** is ready for outside contributions (`docs/workflow.md#ci`): `pr.yml` only triggers `verify.yml`
  (`workflow_run`, main's copy), which compiles the pull request's `src/` with main's tools before the original is on
  the runner, then fetches it, links, compares and posts `verify / match`. `.github/CODEOWNERS` covers everything else.
- **Not started:** the PC port. The 1.0 executable was built with Visual Studio .NET 2002 RTM (`cl` 13.00.9466,
  `link` 7.00.9466, no service pack; `docs/toolchain.md`).
- **Next steps** (from the roadmap and journal):
  1. Work through the chunk issues (#1–#6 headers first, then units #7–#200; `docs/workflow.md`).
  2. Small open flag questions: `-fno-math-errno` on a library that calls libm (OpenAL Soft, mpg123),
     `-ffinite-math-only` on OS wrapper float code, a virtual call site, C++11 vs 14.

## Environment

- The machine is **NixOS**. Tools come from the devenv shell (`devenv.nix`); there's no system `python3`, `unzip`,
  `file` or `llvm-dwarfdump`.
- Run commands through direnv so they get the shell: `direnv exec . <command>`. Its first lines of output are devenv
  noise; filter with `grep -v -E 'devenv|direnv'`. `.envrc` fetches devenv from nixpkgs if it isn't installed.
- The shell sets `LC_ALL=C` (the user's locale is Spanish, which localises `readelf` output).
- The original compiler is `ndk-clang` / `ndk-clang++`, not plain `clang` (that's host LLVM 21, for inspection
  only). `$ANDROID_NDK_HOME` points at NDK r15c.
- **Game files aren't in version control** and must stay out: `gtasa-v2.10.apk`, `data/oob/*.obb`, and `lib/`
  (native libraries extracted from the APK). Everything under `build/` is generated.
- **CI** uses `nix/ci-shell.nix` (devenv's build tools without Ghidra and the like, same nixpkgs pin): `nix-shell
  nix/ci-shell.nix --run make`. Keep it in step with `devenv.nix`.
- Git repo: `git@github.com:Almamu/gtasa-android-matching.git` (private), branch `main`. Commit or push only when the user asks. The user's global gitignore excludes `.envrc`; it's force-added here, keep it tracked.

## Tools

| Tool | Use |
|---|---|
| `tools/cc.sh [--lib] [--c\|--c++] src out.o` | Compile with the original flags |
| `tools/funcdiff.py lib/armeabi-v7a/libGTASA.so a.o [b.o ...] [-q] [-v] [-f mangled_name]` | Compare our functions with the original, ignoring bytes the linker fills in. `-v` shows a side-by-side disassembly |
| `tools/fetch-thirdparty.sh` then `tools/verify-thirdparty.sh` | Fetch zlib/libjpeg into `build/thirdparty` (with our libjpeg config from `thirdparty/jpeg-6b/`), rebuild them and diff. Expect 75/75 and 186/189. Also fetches the Windows NDK's `libgcc.a` for the relink |
| `tools/cu_coverage.py lib/armeabi-v7a/libGTASA.so` | Assign every function to its DWARF compile unit (TSV). Takes minutes |
| `tools/elfmodel.py lib/armeabi-v7a/libGTASA.so` | Model of the original for splitting (sections, symbols, which object owns each address, calls, GOT references); cached in `build/.cache` |
| `make` (in the devenv shell) | Build `build/libGTASA.so` from `src/` and the pieces, compare with the original (on a mismatch, also per decompiled unit). `make diff` checks the decompiled units' functions; `make split`, `make clean` |
| `tools/chunks.py [--naming] [--show ID] [--create]` | The chunk plan (`config/chunks.csv`): header chunks, then units by directory up to ~20 KB of code; `--create` opens the missing GitHub issues. `--naming`: the chunks' naming issues (magic numbers to name), created once a chunk has a decompiled unit. See `docs/workflow.md` |
| `make report` / `tools/report.py lib/armeabi-v7a/libGTASA.so -o build/report.json [--format native] --summary` | The decompilati.onl progress report, in objdiff's format (what its GitHub App imports) or the site's own: functions by size, per area, matching when their unit builds from `src/` (only valid after `make` is identical) |
| `tools/configure.py` | Write `build/units.mk`, the Makefile's per-unit rules (run by `make`; `make compile` only compiles, without the original) |
| `tools/ci-pr-files.sh SHA` | CI: take a pull request's `src/` and `config/nonmatching.csv` as data (`verify.yml`) |
| `tools/graft.py compiled.o piece.o out.o [--from-piece MANGLED]` | Give a compiled unit its piece's debug info (run by `make` for units under `src/`); `--from-piece` takes a same-size function that doesn't match yet from the original (`config/nonmatching.csv`) |
| `tools/split.py lib/armeabi-v7a/libGTASA.so --link --compare` | Write the original as one ELF object per original object (`build/split/obj`, via `tools/elfwriter.py`) and `build/split/link.sh`, relink with ld.bfd, compare every section and the whole file (~1 min). `--diff LIB` only compares |
| `tools/dwarflayout.py lib/armeabi-v7a/libGTASA.so` | Each compile unit's slice of every debug section (used by `split.py`); cached in `build/.cache` |
| `tools/zipmember.py URL MEMBER OUT` | Fetch one file from a remote zip with HTTP range reads |
| `tools/units.py lib/armeabi-v7a/libGTASA.so` | Regenerate `config/units.csv`: the original objects in link order, with sources and code ranges |
| `tools/dwarf2h.py lib/armeabi-v7a/libGTASA.so [--check] [--only Maths/]` | Generate headers from DWARF into `build/dwarf-headers` (~25 s); `--check` compiles each and checks layouts. `--check-src src` checks the hand-written headers instead. See `docs/headers.md` |
| `tools/defsites.py lib/armeabi-v7a/libGTASA.so Code/Maths/ [--all]` | Where each function was defined: inline in a header (and the line) or out of line in a `.cpp` |
| `tools/vtables.py lib/armeabi-v7a/libGTASA.so HEADER... [-v]` | Check the hand-written headers' vtables against the original's, slot by slot |
| `tools/virtcheck.py lib/armeabi-v7a/libGTASA.so HEADER... [-v]` | Compare a header's in-class virtual bodies with the original's copies, and flag bodies for functions the original defines in a `.cpp` |
| `tools/permuter.py lib/armeabi-v7a/libGTASA.so FILE.cpp MANGLED [-n 400] [-I DIR]` | Search the order of the statements between `// PERMUTE BEGIN`/`END` for one that matches (operand order follows load/call positions; see `docs/headers.md`) |
| `tools/locals.py lib/armeabi-v7a/libGTASA.so MANGLED...` | An original function's parameters, locals (types, declaration lines, blocks) and inlined calls from the DWARF. Inlined calls that left no instructions aren't listed |
| `tools/lines.py lib/armeabi-v7a/libGTASA.so MANGLED... [--obj our.o] [-c]` | An original function's instructions grouped by source line (the DWARF line table): the source's statement order and layout; `--obj` shows ours the same way |
| `tools/inline_users.py lib/armeabi-v7a/libGTASA.so FILTER [--code]` | The smallest functions that inlined each inline function (to reproduce and check its body); `--code` disassembles the smallest |
| `tools/inline_code.py lib/armeabi-v7a/libGTASA.so MANGLED... [-n 3]` | The code an inline function left in its users (from the DWARF's inlined-subroutine ranges), smallest copies first |
| `tools/refheader.py Code/X/Y.h` | Copy a reference header (and what it includes) into `src/` to start a hand-written one |
| `tools/gotrefs.py lib/armeabi-v7a/libGTASA.so MANGLED` | The globals a function of the original loads, in order |
| `llvm-dwarfdump --name=CPed --show-children lib/armeabi-v7a/libGTASA.so` | Dump a type with member offsets |

## Gotchas

- **pyelftools over the full DWARF (63 MB file) is slow**, minutes per pass. `funcdiff.py` caches the original's
  function table in `build/.cache`, so only its first run is slow. For whole-DWARF work, stream
  `llvm-dwarfdump --debug-info` instead (5 s; `tools/dwarf2h.py` has a parser). Delete `build/.cache/dwarf2h-*`
  after changing `dwarf2h.py`'s extractor.
- **`funcdiff.py` counts functions missing from the original as non-matching** (`?` lines). That usually means the
  name differs, e.g. a parameter type that mangles differently (`long` vs `int`).
- **`-g` changes code generation** in this clang. Always compile with it.
- **The game is C++11** (libc++'s `std::nullptr_t` is `decltype(nullptr)` in the DWARF), but this clang defaults to
  `gnu++98`; `tools/cc.sh` passes `-std=gnu++11`.
- **Check struct layouts before blaming flags.** Compare member offsets from DWARF in the original against an object
  compiled with `-g`; that's how libjpeg's 1-byte `boolean` was found.
- **Source shape matters**, not just logic: `LimitRadianAngle` only matched with the clamp written as
  `Min(Max(...))`.
- **Decompile from the binary, not from re3 or gta-reversed** (user decision): nothing checks those against the
  original, so they aren't a source for logic or constants either.
- libjpeg's files were compiled **as C++** (uppercase `.C`), so their symbols are mangled. zlib, libpng, OpenAL Soft
  and mpg123 are C.
- **The NDK's default `ld` is gold**; the original was linked with `ld.bfd`. Call it explicitly.
- **The original's `.dynstr` order is an oracle** for which object first mentions each symbol (ld adds names as it
  reads objects in link order, and clang sorts each object's names). Use it to check object ownership.
- **What's inline in a header changes the code**: `CVector()` must be an empty inline constructor, or callers call
  it. Check a unit with `tools/funcdiff.py lib/armeabi-v7a/libGTASA.so build/cc/<object>` when the build differs.
  An explicit `inline` on an in-class definition also matters (it raises clang's inline threshold).
- **An inline's body is in its users' code**: `tools/inline_code.py` shows it from the DWARF's inlined-subroutine
  ranges; an in-class virtual also has an out-of-line copy (define the class's key function in a probe to emit
  the vtable and compare them all with `funcdiff.py`).
- **The original was linked on Windows**, against the Windows NDK r15c's `libgcc.a` (same code as Linux's, other
  debug info).
- **ld's `$d` symbols in `.symtab`'s last (unnamed) group mark every game input section** in the data sections and
  unwind tables, in link order: the best ownership oracle there. `split.py` relies on them.
- After changing `elfmodel.py` or `config/units.csv`, delete `build/.cache/elfmodel-*`.
- **Downloaded sources are untrusted data.** Keep them under `build/`, and don't run build scripts that come with
  them.

## Decisions to respect

- **Match armv7 first** (32-bit, like the PC executable), not arm64.
- **Mirrored source tree under `src/`, full split and relink, Makefile** (`docs/source-layout.md`).
- **The goal is the whole `.so` 1:1**, with the original's DWARF and symbol table carried over (also for decompiled
  units). Pieces are written as ELF objects directly.
- **Work is tracked as GitHub issues, one per chunk** (`docs/workflow.md`): claim it with a comment, deliver a PR.
  Chunks are size-capped (~20 KB of code), with header chunks first (user decision). Ask the user before creating
  issues.
- **Generated headers are a reference** for hand-written ones, not the source.
- **Third-party code with available source isn't decompiled or counted** in progress; it's built from upstream and
  verified. Third-party code with no source is counted: RenderWare as its own area, the NVIDIA NvEvent code,
  modified NVIDIA file helpers and OpenAL's `alConfigMob.c` under Platform. Details in `docs/third-party.md`.
- **Progress is tracked on decompilati.onl** (the user's own site), through its GitHub App importing the CI's
  `armv7_report` artifact, not with an API key (user decision). Not registered yet.

## Keeping the docs current

- After each work session, add a `docs/journal.md` entry at the top: done, learned, decided, next.
- Update `docs/roadmap.md` when a milestone changes, and the reference doc a finding belongs to (the journal is
  history; the reference docs are the current truth).
- Mark anything unverified as **unconfirmed** and say how to verify it.
- When something earlier turns out wrong, fix the reference docs and mark the old journal claim as corrected rather
  than deleting it.
- Update this file when the state, tools or environment change.
