# arm64: an fadd with no line of its own after a loop's phis

Family: 4.5

**Symptom:** arm64: at a loop's top the original computes `z + 0.5f` before the loop body's first conversion
(`fadd s11, s0, s8` before `scvtf`), and that `fadd` has no row of its own in the line table (it takes the previous
row's line); ours computes it after, on its statement's line (`v1.z = z + 0.5f;`).

**Try:** keep the offset in the loop-carried variable (`float z = ... + 0.5f;` before the loop, `z = ... + 0.5f;` at
its end, `v1.z = z;`): InstCombine folds the phi of two `fadd`s into one `fadd` of a phi, placed right after the phis
and with no debug location. Moving the IR's `fadd` above the `lifetime.start` of the body's local confirmed it first
(the IR has to be renumbered after the move). `CPedGeometryAnalyser::IsWanderPathClear` matched this way, on both
architectures.
