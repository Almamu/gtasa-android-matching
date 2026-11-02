# A field reloaded for a switch after null tests the original lost

Family: 4.9

**Symptom:** the original reloads a pointer's fields for a `switch` (`ldr r0, [r2, #0x388]; ldrb r0, [r0, #0xde]`)
that an earlier test already loaded, through the same pointer register, and has no null test of that pointer
anywhere, while ours reuses the earlier load. Null-testing the pointer in the earlier conditions (as their columns
said) brings back the original's code around them but either keeps a `cbz` or PRE-loads from a constant address
(`mov r0, #0x388; ldr r0, [r0]`) on the null path. `-mllvm -enable-load-pre=false` matches: GVN's load PRE must not
fire on the switch block.

**Try:** a second null test on another path into the same block, so the null value reaches the switch block from two
predecessors (GVN's `PerformLoadPRE` gives up with more than one unavailable predecessor; `-debug-only=gvn` shows
"GVN REMOVING PRE LOAD" when it doesn't). The later SimplifyCFG then removes each null edge (a phi with a `null`
incoming value feeding a load in its own block is undefined, `removeUndefIntroducingPredecessor`), leaving the
reloads and no test. In `CTaskComplexCarSlowBeDraggedOutAndStandUp::CreateFirstSubTask` it was
`if (pPed->m_pMyVehicle)` around `PlayerAboutToExitVehicleAsDriver()`: the line table puts that call one level
deeper (column 4) than its `if (pPed == ...)` (condition at column 5) allows without another statement between.
