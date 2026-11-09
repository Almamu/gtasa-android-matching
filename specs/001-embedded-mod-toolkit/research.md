# Research: Embedded Mod Toolkit

Phase 0 of [plan.md](plan.md). Each entry: the decision, why, and what else was weighed. Facts about WAMR come
from the 2.4.5 release tarball the prototype vendored (paths below are inside it); facts about the game from `src/`.

## R1. Mod runtime and execution tiers

- **Decision**: WAMR 2.4.5, vendored unmodified under `thirdparty/wamr/`, built by our own CMake/Make rules (never
  its scripts). First release: the fast interpreter on every platform. A compiled tier is a later feature (JIT on
  x86-64; AOT through `wamrc` elsewhere), allowed only if the same test mods give the same results.
- **Rationale**: maintainer decision; the interpreter is the only tier WAMR offers on all six game builds
  (`README.md` "Supported architectures": X86-64, X86-32, ARM, THUMB, AArch64; fast JIT only for X86_64 in
  `core/iwasm/fast-jit/iwasm_fast_jit.cmake`). Prototype on i386: fast interpreter ≈9.6× native on float maths,
  classic ≈26×; 25–40 ns per boundary crossing.
- **Alternatives**: wasm3 (smaller, "minimal maintenance phase" per its README); Wasmtime/Wasmer (no 32-bit ARM or
  i386 JIT); a script language (Lua bytecode isn't portable between 32- and 64-bit builds).

- **Measured** (T083, SC-004; 1,800 game frames, the test mode's frame times after the first 30 and the time spent in
  the toolkit's entry points, the mods' calls and the game drawing their text included). The game holds 30 frames a
  second, so the mean frame time hides small costs; the toolkit's own time is the measure.
  - Linux game, i686, on Xvfb with Mesa's software GL, three runs each: without mods the mean frame was 33.5–34.2 ms
    and the toolkit 6–7 µs a frame (0.02%); with the two examples 33.5–33.6 ms and 47–131 µs (0.14–0.39%). Under
    1.02×. Each examples run had one frame window with 23–37 ms in the toolkit, not seen in the frame times (longest
    57–72 ms, against 91–612 ms without mods); likely the first text drawn with the software renderer,
    **unconfirmed** (time `game::FlushText` alone to check).
  - Android emulator, armeabi-v7a through the translation layer, one run each: 40.7 ms mean without mods (toolkit
    13.5 µs), 42.0 ms with the examples (toolkit 157 µs, 0.37%; longest window 36 ms). The 1.3 ms difference is
    mostly not the toolkit's (0.16 ms of it): a translated, software-rendered emulator is noisy. **A real device is
    still to be measured** (before a release).

## R2. Per-platform WAMR configuration

- **Decision**: one configuration header for every platform: `WASM_ENABLE_INTERP=1`, `WASM_ENABLE_FAST_INTERP=1`,
  `WASM_ENABLE_INSTRUCTION_METERING=1` (R6), `WASM_ENABLE_LOAD_CUSTOM_SECTION=1` (R5), `WASM_ENABLE_BULK_MEMORY=1`,
  `WASM_ENABLE_REF_TYPES=1`; no WASI, no threads, no SIMD, no libc-builtin. Per-platform parts only: the platform
  directory and the native-call shim.

  | Game build | WAMR platform | Native-call shim (`core/iwasm/common/arch/`) |
  |---|---|---|
  | Android armv7 | `android` | `invokeNative_arm.s`, WAMR target `ARMV7` (the game's `armeabi-v7a` uses the base, soft-float ABI: `readelf -A` shows no `Tag_ABI_VFP_args`, so not the `_vfp` shim; checked in T062) |
  | Android arm64 | `android` | `invokeNative_aarch64.s` |
  | Linux i686 | `linux` | `invokeNative_ia32.s` (prototype) |
  | Linux x86-64 | `linux` | `invokeNative_em64.s` |
  | Windows x86 | `windows` | `invokeNative_ia32.asm` (MSVC) or `.s` (MinGW/clang) |
  | Windows x86-64 | `windows` | `invokeNative_em64.asm` / `invokeNative_mingw_x64.s` |
- **Rationale**: identical feature flags keep behaviour identical (Principle I); the shim is the only
  architecture-specific code.
- **Alternatives**: WAMR's `build-scripts/runtime_lib.cmake` (not allowed: downloaded build scripts aren't run).

## R3. Android game builds

- **Decision**: a new `make game ARCH=armv7|arm64` target links a separate `build/game/<arch>/libGTASA.so` from the
  same compiled units the matching build uses (`build/cc`, `build/arm64/cc`), plus the toolkit and WAMR objects,
  with `--wrap` flags for the hook points and configure-time patched copies (R4) where needed, with ld.bfd. The
  matching build's rules and outputs are untouched. `tools/mkgame-apk.sh` then replaces `lib/<abi>/libGTASA.so` in
  the player's own APK and re-signs it with a local key the player generates; nothing is downloaded or shipped.
- **Rationale**: reuses the exact objects that are proven identical, so the game build is the original game plus
  the toolkit and nothing else (spec FR-005). Linking separately keeps FR-004.
- **Built** (T063, T065): WAMR 2.4.5 and the toolkit compile with NDK r15c's clang (its Linux build, `tools/cc.sh`
  with `GTASA_CLANG=linux`) for both ABIs, with `--lib`'s flags (no `-ffinite-math-only`), no fused multiply-add and
  hidden visibility; the link adds the NDK's `libc++_static.a` and `libc++abi.a` (kept local with `--exclude-libs`)
  for the toolkit's `std::string` and `std::vector`. `make game` (`toolkit/game.mk`, `toolkit/gen/gamelink.py`) links
  the matching build's objects again, `Main.o` swapped for the patched one (`toolkit/patches/`). Checked by its
  symbols (the wrappers, the render hook resolved, nothing of libc++ exported), not yet on a device.
- **Open points for implementation**: re-signing changes the APK's
  signature, so a player must uninstall the store version first, and Android removes its data then: the guide must
  say how to back up saves.
- **Alternatives**: patching the original `libGTASA.so` binary (breaks Principle I's "never depend on addresses");
  building Android from `port/`-style CMake with a modern NDK (a second compiler would make the game build differ
  from the proven objects for no gain).

## R4. Hook mechanism

- **Decision**: each hook point is one row in `toolkit/hooks.csv` (symbol, kind: observe, replaceable, event or internal, which
  platforms, mechanism). Mechanism is `wrap` when every caller is in another object (checked by a tool over each
  build's relocations), else `patch`: a configure-time patch to a copy of the unit (as `port/linux/patches/`), which
  calls a toolkit function. A generated wrapper per hook runs: observers' `before` in load order → the replacing
  mod's function, or the original → observers' `after` in load order.
- **Rationale**: `--wrap` works with ld.bfd (Android, Linux) and costs nothing in the source; the prototype showed
  it misses same-object calls (`FrontendIdle` in `Main.cpp`), so patches fill the gap. It also misses copies the
  compiler inlined into the defining object, which leave no relocation at all: `DoRWStuffEndOfFrame` is inlined into
  `Main.cpp`'s `Idle` and `FrontendIdle` (T031), so `tools/wrapcheck.py` reads the object's DWARF for
  `DW_TAG_inlined_subroutine` copies too, and `event.render` is a patch. One table keeps hook points
  documented (FR-017) and testable per platform.
- **Windows**: MSVC's linker has no `--wrap`. Use clang/lld-link or MinGW ld (both have `--wrap`/`/wrap`
  equivalents: **unconfirmed** for lld-link; the PC port's spec checks it by linking a two-object test with
  `lld-link /wrap:` before choosing) for the PC port, or generate a trampoline table at build time.
  Decided when the PC port starts; the hook table's format doesn't change.
- **Alternatives**: `-finstrument-functions` (observe only, slows everything); runtime code patching (depends on
  addresses: violates Principle I).

## R5. Mod package and manifest

- **Decision**: a mod is a `.gtamod` file: a stored (uncompressed) zip with `mod.wasm` at its root and any data
  files under `data/`. The manifest is a WebAssembly custom section `gta.manifest` inside `mod.wasm` (so a bare
  `.wasm` is also a valid, data-less mod). The toolkit reads packages with its own small reader
  (`toolkit/core/package.cpp`, T028), not the game's `ZIPFile`: `ZIPFile::Initialize`
  (`src/OSWrapper/OS_BASE/LIB/LIBZipFile.cpp`) copies each entry's name into `char filename[128]` on the stack with
  the length the file gives, unchecked, so a package from anyone could overflow it. The toolkit's reader checks
  every header against the file's size, takes stored entries only, checks each entry's CRC and the path rules, and
  needs nothing from `src/` (the host test program uses it as it is). Packages never go through `ZIP_AddStorage`
  either, which would let a mod shadow the game's files.
- **Rationale**: one file to publish (spec Story 1); the manifest can't drift from the code; no new zip or JSON
  library.
- **Manifest encoding**: a small, fixed binary format defined in [contracts/manifest.md](contracts/manifest.md)
  (length-prefixed strings, little-endian), written by the SDK's build script from a text file.
- **Alternatives**: JSON manifest next to the module (needs a parser in the game, can drift); compressed zips (the
  game's reader handles stored entries only: checked in T028, `ZIPFile::Initialize` takes each entry's compressed
  size as its length and never decompresses); the game's `ZIPFile` (above: not safe on untrusted files).

## R6. Time budgets

- **Decision**: WAMR instruction metering (`wasm_runtime_set_instruction_count_limit`, `doc/build_wamr.md`
  "Instruction metering", implemented in both interpreters). Each callback gets a fixed instruction budget; over the
  soft limit is reported, hitting the hard limit terminates the call and disables the mod.
- **Off for now** (maintainer decision, 2026-11-09): the budget code stays (`toolkit/core/budget.cpp`, behind
  `GTASA_MODS_BUDGETS`, default 0), so calls run without a limit and a mod that never returns hangs the game; the
  endless-loop test is parked in `toolkit/sdk/tests/.off/`. Spec FR-009's time budget and Story 2's scenario 4 wait
  for it.
- **Set** (T046, `toolkit/core/budget.h`): soft 2,000,000 and hard 10,000,000 instructions per call. Measured: the
  test and example mods' largest calls are 10 to 2,574 instructions (us1_state's), so the planned "10x the largest"
  would have been about 26,000, too tight for real mods; the limits come from time instead: on the x86-64 host the
  fast interpreter ran an endless loop to the hard limit in about 20 ms, so the soft limit is a few milliseconds and
  the hard one about a frame, several times longer on a slow phone, once, before the mod is disabled. WAMR's fast
  interpreter keeps the count in a local and never stores it back, so the soft limit needs one change to WAMR
  (`thirdparty/patches/wamr-2.4.5/instruction-count-writeback.patch`, in `VENDOR.md`).
- **Rationale**: counting instructions gives the same verdict on every platform and every machine (a wall-clock
  watchdog would disable a mod on a slow phone and not on a PC, which breaks Principle I); no watchdog thread.
- **Alternatives**: `wasm_runtime_terminate` from a watchdog thread (time-based, platform-dependent).

## R7. Handles

- **Decision**: handles are the game's script pool references (`CPools::GetPedRef`, `GetVehicleRef`,
  `GetObjectRef`: slot index × 256 + the slot's reference byte). Every API call validates the range and the
  reference byte through the pool (`CPool::GetAt` checks the byte, the toolkit checks the range: prototype finding);
  a removed object's handle stops validating because the slot's reference byte changes.
- **Rationale**: spec FR-012; same as the game's scripts, so stale handles are caught the way the game catches them.
- **Limit**: the reference wraps after 128 reuses of a slot (`CPool::SetReference` keeps 7 bits,
  `src/Code/Templates/Pool.h`; the flags byte's top bit marks a free slot), the game's own limitation; documented
  (spec Edge Cases, the guide), not fixed. A handle names an object in one pool, so the same value can be a live ped
  and a live vehicle: an import's class says which pool it reads. A toolkit-side generation counter per slot would close it, but would need a hook on
  every pool allocation; not in the first release.

## R8. Files

- **Decision**: three areas, all through the game's own file layer (`OS_FileOpen` with `OSFDA_Storage` /
  `OSFDA_User`, `src/OSWrapper/OS_BASE/OS/OSFile.h`), so Android's OBB/APK reads keep working:
  `pkg:` (the mod's package, read-only, through the toolkit's package reader, R5), `game:` (the game's data, read-only), `data:` (read-write,
  `mods/<mod-id>/` under the user area, quota per mod). Paths: ASCII, `/`-separated, relative, no `.`/`..`
  components, no characters any supported file system rejects, compared case-insensitively and stored lowercase.
- **Rationale**: spec FR-025 to FR-028; the game's layer already handles each platform's storage.
- **Built** (T059, T060): `game:` through `OS_FileOpen(OSFDA_Storage, ...)` as planned (checked in the Linux game:
  `data/default.dat` comes from the OBB, in any letter case). `data:` through the toolkit's backend as plain files
  under `<user area>/mods/<id>/` instead of `OSFDA_User`: the user area is a plain directory on every platform, and
  the backend can create folders and measure the quota (16 MiB, `-7` past it, logged once; truncating gives the
  space back). Files are written in order (write or append), so `file_seek` works on data files open for reading.

## R9. Network

- **Decision**: non-blocking TCP and UDP sockets owned by the toolkit, polled once per frame: `connect`, `listen`,
  `accept`, `send`, `recv`, `close`, and a name lookup run on a worker thread; results reported as events. Any host
  and port once permitted (spec FR-030); a per-mod connection cap. Platform backend: BSD sockets (Android, Linux),
  Winsock (Windows).
- **Rationale**: never blocks the frame (FR-031); events keep mod code single-threaded, the same everywhere.
- **Alternatives**: WAMR's socket support (`doc/socket_api.md`) exposes WASI-style blocking sockets and needs WASI.
- **Built** (T075–T077): `toolkit/core/net.cpp` (states resolving → connecting → open → closed; one lookup thread;
  events queued while polling and delivered in order before `on_frame`), `toolkit/api/api_net.cpp` (arguments and the
  permission), `toolkit/backend/posix/net_posix.cpp` (Linux, Android, `mods_host`; Winsock waits for the PC port).
  A UDP listener has no peer addresses in interface version 1: it replies to its last sender (contracts/mod-abi.md).
- **Measured** (T078, the Linux game with SDL's offscreen driver, 900 game frames, test mode's frame times after the first 30): without mods the
  longest frame was 75–76 ms (two runs), the mean 33.5 ms; `us6_echo_client` connecting to an unreachable address
  (`10.255.255.1`, its TCP connect never answered): longest 68 ms, mean 33.5 ms; to a server that accepts and never
  reads (its send buffer fills, then `-5`): longest 71 ms, mean 33.5 ms. No frame longer than without the mod
  (FR-031).
- **Checked** (T079): the echo set in one `mods_host` (CTest `set_net_echo`), in two (`net_two_programs`,
  `toolkit/host/net-test.sh`, a random free port), and the server in `mods_host` with the client in the Linux game:
  10,000 TCP records back in order and 1,000 UDP datagrams intact each time (SC-009). Across machines: the server in
  the Linux game, the client in the Android emulator (armeabi-v7a) connecting to the host as `10.0.2.2` (the
  emulator's address for it; `adb reverse` forwards TCP only): the same. `us6_denied` gets `-3` from every call in
  `mods_host`, the Linux game and the emulator (24 test mods, all ok). The permission notice is drawn through the
  mods' text path, which shows on screen; the notice itself wasn't looked at on a screen.

## R10. Permissions

- **Decision**: the manifest declares `network`. First release: permissions live in `mods/permissions.cfg` in the
  user area; on first load of a mod asking for network the game shows an on-screen notice (drawn by the toolkit every frame
  with the same text drawing mods use, after the mods' render callbacks, R16) that it is waiting for
  permission, and the guide says how to grant it. An in-game permission dialog follows once the toolkit has a menu
  hook (later feature). Withdrawing = editing the file; takes effect at the next start.
- **Rationale**: a settings file is the same on every platform; an in-game dialog needs frontend hook points not
  yet mapped. Spec Story 6 allows "asked, or the game's settings say".

## R11. Allowed WebAssembly features

- **Decision**: pin the SDK's target features to: MVP + mutable-globals + sign-ext + nontrapping-fptoint +
  bulk-memory + multivalue + reference-types (what clang 21's default needs, and WAMR's defaults enable). The loader
  rejects modules using anything else (SIMD, threads, exceptions, GC, memory64, tail calls).
- **Rationale**: spec FR-022; one fixed set behaves the same on every runtime tier.
- **Checked** (T010, clang 21.1.8): `-mcpu=generic` and the pinned flags (`-mcpu=mvp -mmutable-globals -msign-ext
  -mnontrapping-fptoint -mbulk-memory -mmultivalue -mreference-types`) give the same predefined macros and the same
  `target_features` section: bulk-memory, bulk-memory-opt, call-indirect-overlong, multivalue, mutable-globals,
  nontrapping-fptoint, reference-types, sign-ext. `bulk-memory-opt` (`memory.copy`/`fill`) and
  `call-indirect-overlong` (the longer `call_indirect` table index encoding) come with bulk memory and reference
  types, so the loader accepts them as part of the set.

## R12. Unattended test runs

- **Decision**: a test-only toolkit option (`GTASA_MODS_TEST=newgame`) that, after mods load, starts a new game the
  way the title menu's "start" item does (the function it calls, found in `src/Code/FrontEnd/`), then runs the
  scripted test mods for N frames and exits with their verdict.
- **Rationale**: prototype finding: headless runs stay on the title menu (spec FR-023).
- **Found** (T029): the title menu's new-game item is `StartGameScreen::OnNewGame` (`src/Code/FrontEnd/MobileMenu.cpp`):
  `Menu_NewGame()` (`MobileMenuImpl.cpp`), then `gMobileMenu.Exit()`, `CurrentGameNotResumable = false`; the test
  mode does what the title menu's Start Game does with no saves instead (`MainMenuScreen::OnStartGame`:
  `Menu_PopulateSaves(false)`, `Menu_NewGame()`, `gMobileMenu.Exit()`; `toolkit/game/game.cpp`), after
  `GTASA_MODS_TEST_MENU_FRAMES` frames while `gMobileMenu` is active. Checked in the Linux i686 game: title menu, new game, 300 game frames, verdicts, exit 0.

## R13. Testing layers

- **Decision**: (1) `toolkit/host/`: a host program with the game stubbed (the prototype's `mods_host`) for fast
  unit tests on any machine; (2) the real game builds run headless with R12 (Linux in the checks; Android in the emulator
  of R15, locally; real devices before a release); (3) the matching builds' existing checks, unchanged.
- **Rationale**: Principle V; the host tests catch loader and API faults without the game.

## R14. Determinism across platforms

- **Decision**: same results on every platform come from: integer and float maths inside WebAssembly (deterministic
  apart from NaN bit patterns), fixed-width values at the boundary, and the game builds' own determinism. The game's
  own floating-point differences between x86 and ARM (fused multiply-add on arm64: `-ffp-contract=fast`) aren't the
  toolkit's: test mods compare against tolerances where they read game floats.

## R15. Android emulator for the checks

- **Decision** (maintainer): the Android game builds are tested in the Android emulator, locally, through
  `tools/android-emu.sh` (and `tools/mods-check.sh` when an emulator is available). The CI can't run it, so it isn't a
  merge requirement; a change whose Android run didn't happen says so. The emulator and a system image come from nixpkgs' `androidenv` (pinned with the rest of
  the shell; Google's licence accepted in `nix/android-emu.nix`). On an x86-64 host, an x86-64 system image of API
  30 or later runs ARM apps through its ARM translation layer; `adb install --abi armeabi-v7a` and `--abi
  arm64-v8a` pick the build under test. Headless: `-no-window -no-audio -gpu swiftshader_indirect`, with KVM.
  The player's own APK and OBBs are pushed from the local copy (the same files `make` uses), never committed.
- **Checked** (T072, `system-images;android-30;google_apis;x86_64`, emulator 37.1): the image lists
  `x86_64,x86,arm64-v8a,armeabi-v7a,armeabi`; both the armeabi-v7a and the arm64-v8a game run through the translation layer and render
  on SwiftShader (title menu, a new game's cutscene; the mods' drawn text shows on screen), and the test set passes
  on both (T073: 23 test mods, every verdict ok, the same lines as the host and the Linux game, SC-001). Found on the way: Android 11's scoped storage keeps `adb`'s shell out of the app's `Android/obb` and
  `Android/data`, so `tools/android-emu.sh` pushes as root through `/data/media/0` and gives the files the app's uid
  (groups `ext_obb_rw` 1079 and `ext_data_rw` 1078) and their SELinux labels, or the game says its OBBs are missing;
  each install gets a new uid, and files an earlier install wrote (the game's `CINFO.BIN`, its settings) stay
  owned by the old one, so the game can't write them and crashed loading a new game, the original game too: the
  script removes the app's `Android/data` folder before installing; a fresh install asks to sign in to the Social
  Club first (the script taps OFFLINE); the mods folder is
  `/storage/emulated/0/Android/data/com.rockstargames.gtasa/files/mods` (the game's storage root plus `mods`).
- **Rationale**: Principle V asks for every toolkit change to be tested on every platform; the emulator is the
  closest the project can get without devices or CI support. Translation runs the real ARM code of the game build, the toolkit and WAMR's ARM shims, but not on an ARM
  CPU, so a release still runs on real armv7 and arm64 devices.
- **Alternatives**: devices attached to the runner (later); qemu-user (no Android runtime for the game).

## R16. Events and drawing

- **Decision** (maintainer): each game event is its own mod export with fixed arguments (`on_new_game`, the network
  events), each backed by a hook point of kind `event`. Version 1's game event: new game (the test). Drawing is
  the mod's own job (maintainer): the toolkit calls each mod's `on_render` export every frame at `event.render`, the
  frame's last 2D drawing step, wherever the game is (title menu, menus, in a game), and `draw_text` draws at once,
  on top of the game, the HUD and menus; called from any other callback it returns `-3`. Positions are screen-height
  fractions so the result is the same at every resolution; the toolkit's own notices are drawn right after the mods'.
- **Rationale**: typed exports are checked by the loader (a wrong signature refuses the mod) and need no event codes;
  drawing only inside `on_render` means the renderer is always ready when a mod draws, the toolkit keeps no text
  buffers, and a mod decides each frame what is on screen.
- **Alternatives**: `draw_text` from any callback, queued by the toolkit and drawn at the end of the frame (the
  previous design): buffers and copies text for every call, and splits one mod's screen between callbacks.

## R17. Handles give access to the game classes

- **Decision** (maintainer): a handle exposes what its game class already has. `toolkit/api/classes.csv` lists each
  exposed member (class, member, kind, arguments, result, check, the C++ call, interface version; T035). A member a
  pool class inherits is listed under each pool class that uses it (`CVehicle::GetPosition` is `CPlaceable`'s),
  since a handle only names an object within its own pool; the SDK's C++ classes are one per pool (`gta::CPed`,
  `gta::CVehicle`, `gta::CObject`) with their inherited members flattened in. Creating and deleting a vehicle are
  the scripts' commands, `COMMAND_CREATE_CAR` and `COMMAND_DELETE_CAR` (`src/Code/Control/script.cpp`), named after
  them; the player's money is `CPlayerInfo::Score` (`src/Code/Core/player.h`);
  `toolkit/gen/genclasses.py` generates the native functions (handle → object with the type check, base classes
  included; the member reached through `src/`'s own headers, so offsets come from the compiler and never from the
  mod), the SDK's C functions and C++ wrapper classes, and the reference table in the guide. Import names are the
  class and member names from `src/` and the DWARF (Principle IV), frozen once released.
- **Rationale**: mods get the game's own vocabulary without depending on layouts or addresses (Principle I); the
  list keeps the interface add-only and lets each member's argument checks be reviewed.
- **Not offered**: members whose type has no fixed-width conversion (pointers to things without a handle kind,
  platform-sized values), and methods whose effects can't be checked; they join when they can.
- **Alternatives**: exposing every member automatically (no review of what a method does with bad arguments, and the
  interface would change whenever a header gains a member).
