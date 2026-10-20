**Symptom:** ours computes a subexpression (`w / 640.0f`) before an `if` and reuses it in both branches; the
original computes it in each branch.

**Try:** clang hoists the instructions both branches start with. Change the first operand in one branch:
`CTheScripts::MessageWidth * (RsGlobal.screenWidth / 640.0f)` instead of `RsGlobal.screenWidth / 640.0f * ...`
(`CHud::DrawSubtitles`). The same hoisting of a load is what's left in `CHud::DrawAreaName`/`DrawVehicleName`
(`wip/Code/FrontEnd/hud.cpp`); `-mllvm -opt-bisect-limit=N` on `tools/cc.sh` finds the pass that does it.
