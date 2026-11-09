# 2026-11-09: The modding toolkit, from spec to a working MVP (US1, US2)

On the feature branch `001-embedded-mod-toolkit` (maintainer decision: nothing of it merges to `main`), through Spec
Kit: constitution v1.5.0, then `specs/001-embedded-mod-toolkit/` (spec, plan, research, contracts, tasks), then the
tasks. Each pull request names its task IDs (`toolkit T028: ...`) instead of an issue.

## Done

- **Phases 1 and 2** (#2381–#2387): the Linux port's patch fixed; WAMR 2.4.5 vendored; the SDK (`gta_mod.h`, the
  manifest and package scripts, `build-mods.sh` with clang 21); the runtime core, the log, the backend, the manifest
  parser; the hook table and its generator; `tools/wrapcheck.py`; `GTASA_MODS` in the Linux port (OFF stays
  byte-identical to `main`'s build).
- **US1** (#2388–#2394): the loader (packages, `order.cfg`, the mods folder); hooks for mods; the new-game
  (`Menu_NewGame`) and render (`DoRWStuffEndOfFrame`) events; the unattended test mode (`GTASA_MODS_TEST=newgame`:
  title menu, new game, game frames, verdicts, exit status); drawing from `on_render`; the `pkg:` file area; the game
  classes through handles (`toolkit/api/classes.csv`, `toolkit/gen/genclasses.py`); `peds_near`, a toolkit helper.
- **US2** (#2395): broken-mod tests, instruction budgets, the first replaceable hook (`player.set_wanted_level`,
  `CPlayerPed::SetWantedLevel`), conflicts resolved at load.
- Checked each step in `mods_host` (the game stubbed) and in the Linux i686 game, headless and unattended, with the
  player's game data unpacked into a worktree's `build/` (never committed): 21 test mods and 6 sets, every verdict
  ok.

## Learned

- **The game's `ZIPFile` isn't safe on untrusted files**: `ZIPFile::Initialize` copies each entry's name into a
  128-byte stack buffer with the length the file gives. The toolkit reads packages with its own strict reader
  (research R5). The game's reader also takes stored entries only (it never decompresses).
- **`--wrap` misses inlined copies**, not only same-object calls: `DoRWStuffEndOfFrame` is inlined into `Main.cpp`'s
  `Idle` and `FrontendIdle`, with no relocation left. `tools/wrapcheck.py` now reads the object's DWARF for inlined
  copies; `event.render` is a configure-time patch (`toolkit/patches/`).
- **Script references wrap after 128 reuses** of a slot (`CPool::SetReference` keeps 7 bits), not 256; and a ped's
  and a vehicle's handle can be the same number, so a base-class member is listed under each pool class.
- The game changes directory before `game.init`: a relative `GTASA_MODS_DIR` is resolved from where it started.
- WAMR's fast interpreter never stores what's left of an instruction budget; one patch makes it
  (`thirdparty/patches/wamr-2.4.5/`).
- The armv7 game uses the base (soft-float) calling convention: WAMR's `ARMV7` target, `invokeNative_arm.s`.

## Decided

- With the maintainer: Android emulator runs are local, not a merge requirement (constitution v1.5.0); handles give
  access to the game classes' members; one export per event; drawing from an `on_render` callback; `peds_near` as a
  toolkit helper with an example mod; no GitHub issues for this feature; the instruction budgets **off for now**
  (the code stays behind `GTASA_MODS_BUDGETS`; the endless-loop test is parked in `toolkit/sdk/tests/.off/`).
- Budget sizes from time, not "10x the largest test call" (research R6), for when they're back on.

## Next

- US3 (the modders' guide, the version-1 archive), US4 (`game:` and `data:` files), US5 (Android game builds and the
  emulator).
- Unconfirmed: that mods' text shows on screen (the runs are headless); the health setter's range (`CPed::SetHealth`
  has no body in `src/`).
