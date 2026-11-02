# `ite` with both constants predicated is an if-converted diamond, not a select

Family: 4.2

**Symptom:** the original picks between two constants with `cmp; ite eq; movweq rX, #A; movne rX, #B`, with both
moves after the compare. Ours has `movw rX, #B; cmp; it eq; movweq rX, #A` (or the reverse), whichever way the
`?:` or the test is written. No IR `select` gave the original's form in any test: ARM's selects keep one move
unpredicated. The `ite` comes from the IfConverter predicating a machine-level diamond, so the IR that reached codegen still had two
blocks there. The usual sources are a `switch` (`CTaskSimpleBikeJacked::FinishAnimBikeHitCB`,
`CTaskSimpleCarSlowDragPedOut::MakeAbortable`'s inlined `ComputeAnimID`) and two calls that SimplifyCFG can't sink
into one because their results are unused (void calls or constructors, `CPed::KillPedWithCar`'s `ReportCrime`,
`CTaskComplexLeaveCar::CreateSubTask`). Unsunk calls keep each move's own line (the call's) in the line table;
moves with no row of their own are phi copies (a switch's, or blocks feeding a sunk call). ARM runs a SimplifyCFG just before ISel (`-arm-atomic-cfg-tidy`) that folds a
diamond of empty single-predecessor blocks back into a select, so a branch only survives if that pass can't fold it.
Not yet solved for `CTaskComplexEnterCarAsPassengerWait::CreateFirstSubTask` (TaskCar.cpp).

**Try:** read the moves' line-table rows first: with the calls' lines, look for unsunk void calls in the source;
with no rows, they're phi copies of a switch or of branches. Edit the final IR into branches and compile it with
`-mllvm -arm-atomic-cfg-tidy=0` to prove the shape, then look for a source whose IR keeps that branch through the
pre-ISel SimplifyCFG.
