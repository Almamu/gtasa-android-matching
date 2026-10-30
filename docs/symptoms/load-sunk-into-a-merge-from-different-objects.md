# One load at a merge point whose base comes from each predecessor

Family: 4.3

**Symptom:** Several paths end with `mov r0, r4` (the parameter) before branching to a common block that starts with
`ldr r0, [r0, #off]` on a line-0 row, while one path arrives with something else in `r0` (another object loaded from the
parameter). Ours computes the same addresses but keeps a value in a register across the merge, spills it elsewhere and
lays the blocks out in another order.

**Try:** Each branch assigns a variable from the same field of a different object, and SimplifyCFG sinks the loads
into the merge with a phi of the base. In `RpHAnimHierarchyUpdateMatrices` the sub-hierarchy branch sets
`hierarchyRootFrame = hierarchy->parentHierarchy->parentFrame` and the other branch `hierarchy->parentFrame`; the
assignment matched only after the nested `if`/`else` of its branch (first in the branch, it didn't).
