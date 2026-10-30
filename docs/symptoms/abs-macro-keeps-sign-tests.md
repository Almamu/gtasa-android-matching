# A sign test after an absolute value survives only with the ABS macro

Family: 4.6

**Symptom:** the original keeps a `> 0.0f` or `< 0.0f` test on a value it just took the absolute value of
(`vcmpe` + `ble`, or a clamp's `< 0` select), where ours folds the test away (`vcmp` + `beq`) or drops the clamp's
lower bound. The `vabs` is attributed to the `.cpp` line, and the DWARF lists no inlined `CMaths::Abs` there.

**Try:** the `ABS(x)` macro instead of `CMaths::Abs` (`fabsf`): LLVM knows `fabsf` is never negative and folds the
test, a select it can't reason about. `CAEVehicleAudioEntity::ProcessReverseGear` (`if (fRatio > 0.0f)` after
`ABS`), `ProcessTrainTrackSound`, `ProcessPlayerTrainBrakes` (a clamp written
`(ABS(x) > hi ? hi : ABS(x)) < lo ? lo : (...)`) and the bicycle functions (`MIN(ABS(x), 1.0)`, a double `1.0`,
then `CMaths::Max(fRatio, 0.0f)`). Where the original shows `vcmp` + `beq` instead, the source really used
`CMaths::Abs` (`ProcessVehicleRoadNoise`).
