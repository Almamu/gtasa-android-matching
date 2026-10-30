# A big switch's shared tails depend on its case list

Family: 4.1

**Symptom:** A switch with ~170 cases that all end in the same return block: everything matches except a few cases
whose last store (`str [r4, #0xc]`) is scheduled before the vtable store, so the original's shared tail isn't formed,
and the literal pool order differs (`CTask::CreateTask`, cases Pause, AttractorRun, AttractorSprint).

**Try:** BranchFolder only looks at the first 150 predecessors of a block (`-tail-merge-threshold`), in predecessor-list
order, which ISel builds in reverse case order. An extra, unhandled case label (one that just `break`s to the end)
changes it: SimplifyCFG removes it with `SwitchInst::removeCase`, which moves the last case into its slot and changes
the selection order. In `CTask::CreateTask` one label (value 0 or 1) matched; every unhandled value as a label didn't.
The original's line table has a line for every enum value, so it listed (or commented out) many. Use
`-mllvm -tail-merge-threshold=N` to confirm the cause.
