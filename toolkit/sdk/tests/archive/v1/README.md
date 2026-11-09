# Interface version 1's test mods, as built

The test mods of `toolkit/sdk/tests/` as `toolkit/sdk/build-mods.sh` built them when interface version 1 was current
(2026-11-09, clang 21.1.8), with their `.expect` files. **Never rebuild or edit them**: they are the proof that a game
build with a later interface still runs version 1's mods unchanged (spec SC-006, task T051). `mods_host` runs them on
every change (the `archive_v1` CTest target); a later version adds its own folder here when it's released.

They're ours, built from this repository's sources, not game files.
