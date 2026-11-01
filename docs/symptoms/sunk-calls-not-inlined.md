# One shared out-of-line call where ours inlines every copy

Family: 4.4

**Symptom:** the original calls a unit-local function (`CTaskComplexSitDownThenIdleThenStandUp::CreateSubTask`,
`CTaskComplexDieInCar::CreateSubTask`) once, as a tail call, with its argument set in each predecessor (`movs r1,
#0xde` before a `tbb`, `movw r1, #0x2c1` … `b` to the shared call), while other calls to it in the same function are
inlined with a constant argument (`DW_AT_const_value` on the inlined parameter). Ours inlines every call and comes out
much longer (296 against 252, 488 against 356 bytes).

**Cause:** SimplifyCFG sinks identical calls from the predecessors of one block into a single call whose argument is
a phi; the inliner then sees a non-constant argument, the callee's whole switch counts, and it isn't inlined. Calls on
paths that `return` directly (or reach another block) aren't sunk, keep their constant and are inlined.

**Try:** the original's local (the DWARF lists `pNextSubTask`, `pFirstSubTask`, `pReturnTask`): assign it in the cases
whose calls were merged and `break`/fall to one `return local;`; write `return Call(K);` in the branches whose copies
were inlined. `CTaskComplexSitDownThenIdleThenStandUp::CreateNextSubTask` (the stand-still case returns, the three
plain cases assign), `CTaskComplexDieInCar::CreateFirstSubTask` (every branch assigns `pFirstSubTask`).
