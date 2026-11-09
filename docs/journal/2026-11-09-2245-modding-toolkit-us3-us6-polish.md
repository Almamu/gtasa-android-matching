# 2026-11-09: The modding toolkit: files, Android, the network, performance (US3–US6, polish)

On the feature branch `001-embedded-mod-toolkit`, after the MVP entry (`2026-11-09-1915-modding-toolkit-mvp.md`).
Pull requests up to #2403 and this one, all into the feature branch, none into `main`.

## Done

- **US3, US4** (files, conflicts, the archive of interface version 1): as `tasks.md` marks them.
- **US5, Android** (#2401, #2402): `make game ARCH=armv7|arm64`, `tools/mkgame-apk.sh` (the player's v2.10 APK, checked by
  sha256, re-signed with a local key), `tools/android-emu.sh` (API 30 x86-64 emulator, both ABIs through its
  translation layer). Both ABIs pass the test set; the guide's Android section for players.
- **US6, the network** (#2403): non-blocking TCP and UDP for mods the player allows (`permissions.cfg`), lookups on
  one thread, events before `on_frame`, 8 a mod. Echo tests: in one `mods_host`, in two (CTest
  `net_two_programs`), `mods_host` against the Linux game, the Linux game against the emulator. Frame times
  unchanged against an unreachable address and a stalled server (research R9).
- **Polish:** the test mode logs frame times and the toolkit's own time per frame; SC-004 measured on Linux and in
  the emulator (research R1: the examples cost 0.14–0.39% of a frame); `docs/roadmap.md` and
  `docs/source-layout.md` have the toolkit; `make` and `make ARCH=arm64` still identical from the feature branch, and
  `git diff origin/main -- src config` is empty.

## Learned

- **The Android crash that held US5 up was the emulator runs' leftovers**, not the toolkit: each install gets a new
  uid, files the old install wrote (`CINFO.BIN`, the settings) stay owned by the old uid, and the game, the original
  too, crashed loading a new game. `tools/android-emu.sh` removes the app's `Android/data` folder first. #2401's
  description blamed the render hook (corrected in a comment there).
- **The emulator reaches the host as `10.0.2.2` for TCP and UDP**; `adb reverse` forwards TCP only.
- **The Linux game holds 30 frames a second**, so a mean frame time hides small costs: the toolkit's time in its
  entry points is the measure (research R1).
- **SDL's `offscreen` driver still renders on the GPU** (through EGL). Unattended Linux runs now go on Xvfb `:99` with
  Mesa's software GL (quickstart.md), as the maintainer asked.
- A Linux game run crashed at the new game with a user folder that didn't exist yet and a relative `GTASA_DATA`
  (and `offscreen`, no `ALSOFT_DRIVERS=null`); with an existing folder and an absolute path it ran. Which of these
  it was is **unconfirmed** (run them one at a time to find out); it isn't the toolkit's, the run had no mods.

## Decided

- Budgets stay written and off (`GTASA_MODS_BUDGETS`, maintainer decision); the guide says a mod that never returns
  hangs the game.
- CI (US7) waits (maintainer decision); polish went first.
- A UDP listener replies to its last sender: interface version 1 has no peer addresses (contracts/mod-abi.md).

## Next

- US7: `tools/mods-check.sh` and the CI job (a rule-file change, for the maintainer's review).
- The `CLAUDE.md` proposal (T086), its own pull request for review.
- A real Android device: the test set, the echo, SC-004 (before a release); the 23–37 ms toolkit window in each Linux
  examples run (research R1, unconfirmed cause).
- Linux x86-64 (T082) and the PC port: each needs its game build first. The newcomer trial of the guide (SC-005)
  needs someone new to the toolkit.
