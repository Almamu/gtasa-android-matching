# One out-of-line call where ours inlines a call per arm

Family: 4.4

**Symptom:** an `if`/`else if` chain whose arms each assign the result of the same small same-unit call with a
constant argument (`pSubTask = CreateSubTask(pPed, X);`) is one call in the original, not inlined, with the arms
only choosing the argument (`movs r2, #...` then a shared tail call); ours inlines each call separately and is
hundreds of bytes longer. The DWARF has no local for the argument, and the merged call keeps one arm's line.

**Try:** make the chain's arms the only unconditional predecessors of their join. The first SimplifyCFG runs before
inlining and sinks a common tail only when every unconditional predecessor of the join block ends with it; an arm
that does something else there (`pSubTask = pTaskSeq;` in the `if` that starts the chain) stops it, and the
inliner then sees constant arguments. With that arm leaving by itself (`return pTaskSeq;`) the four calls sink into
one with a phi argument, which isn't inlined (`CTaskComplexWander::CreateNextSubTask`, #174; the line table's
columns put the chain's conditions at the `if`'s depth, as `else if`s).
