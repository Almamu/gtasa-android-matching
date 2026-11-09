# Test mods that are off

`build-mods.sh` doesn't build this folder (it only reads `tests/*/`, and a name starting with `.` isn't matched).

- `loop_frame`: an endless loop in `on_frame`, which the instruction budget stops. The budgets are off for now
  (maintainer decision, 2026-11-09; `toolkit/core/budget.cpp`), and without them this mod hangs every run. Move it
  back to `tests/` when they're on again.
