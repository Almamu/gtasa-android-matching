# The modding toolkit

The runtime every game build embeds to load mods: WebAssembly modules run by WAMR's interpreter
(`thirdparty/wamr/`), which reach the game only through a versioned interface of fixed-width values and the game's
own script handles. One mod file runs unchanged on all six game builds: Android armv7 and arm64, Linux i686 and
x86-64, Windows x86 and x86-64 (the last three once they play).

The matching builds (`make`, `make ARCH=arm64`) never include it, and nothing here changes `src/`: hooks reach the game
builds through link-time wrapping or patches applied to copies at configure time. The game builds are `port/linux`
with `-DGTASA_MODS=ON` and, for Android, `make game ARCH=armv7|arm64`.

The design and the work plan are in [`specs/001-embedded-mod-toolkit/`](../specs/001-embedded-mod-toolkit/) (spec, plan,
research, contracts, tasks); the guide for players and modders will be `docs/modding.md`.

| Path | What |
|---|---|
| `wamr_config.h` | the one WAMR configuration of every build |
| `wamr-sources.txt` | WAMR's sources per platform and native-call shim |
| `wamr.cmake`, `wamr.mk` | WAMR's build for the ports (CMake) and the Android game builds (Make) |
| `core/` | loader, manifest, conflicts, budgets, handles, files, network, log |
| `api/` | the interface's functions, one file per area; `classes.csv`, the game classes' members mods can use |
| `hooks.csv`, `gen/` | the hook table and the generators (hook wrappers and link flags; class members and the SDK) |
| `backend/` | per platform: `android/`, `linux/`, `windows/` |
| `host/` | `mods_host`, the test program with the game stubbed |
| `sdk/` | the mod side: `gta_mod.h`, the build script, example and test mods |
