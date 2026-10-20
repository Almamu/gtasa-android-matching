---
name: decompile-unit
description: Decompile a chunk of GTA:SA Android units (or one unit) to byte-matching C++ in this repo — claim the GitHub chunk issue, write headers and source under src/, iterate with make diff / funcdiff / permuter until make reports libGTASA.so identical, mark workarounds FAKEMATCH, open the PR. Use when asked to work on a chunk issue, decompile a unit or function, or fix a non-matching function.
---

# Decompile a unit

Follow `docs/decompiling.md` (the playbook) and `docs/workflow.md` (claiming, branches, PRs). Read `CLAUDE.md`
first for the environment (NixOS: run everything through `direnv exec .`).

1. **Claim**: comment on the chunk issue (`gh issue comment N -R Almamu/gtasa-android-matching`), branch from `main`
   as `chunk-<N>-<name>`. Ask the user before creating new issues other than FAKEMATCH cleanup ones.
2. **Know the unit**: its row in `config/units.csv`, its piece in `build/split/obj/` (run `make` once if missing),
   its functions in source order with `tools/defsites.py`, reference headers in `build/dwarf-headers`.
3. **Headers**: hand-write only what the unit needs under `src/` at the original paths; inline functions where the
   DWARF says they were defined. Check with `tools/dwarf2h.py lib/armeabi-v7a/libGTASA.so --check-src src`.
4. **Source**: one file per unit at `src/<source>`, functions defined in the original's source order (layout depends
   on it). Then `make diff`, and `tools/funcdiff.py ... -v -f MANGLED` for one function.
5. **Iterate** with the symptom table in `docs/decompiling.md` §4 (and `docs/symptoms/`): float operation order, operand order from
   load/call positions (`tools/permuter.py`), copy shapes, inline helpers, alias order. Never trust a result from a
   compile that failed: check funcdiff's `OK`/`XX` line, not just a count.
6. **Workarounds**: anything that matches but likely isn't the original's code gets `// FAKEMATCH: <why>` and a
   `cleanup`-labelled issue. Units that don't match go to `wip/`; one or two stubborn same-size functions can go in
   `config/nonmatching.csv`.
7. **Done**: `make` prints `build/libGTASA.so: identical to the original`; header checks pass; `tools/format.sh`
   has formatted the files you changed (CI checks it); general findings in
   `docs/headers.md` (or the doc they belong to) and a new `docs/journal/` entry (new symptoms in `docs/symptoms/`, one file each); commit (with the attribution lines
   the session requires), push, open the PR referencing the issue, then merge it (squash) once `verify / match` and `verify / format` pass (`docs/workflow.md`).
