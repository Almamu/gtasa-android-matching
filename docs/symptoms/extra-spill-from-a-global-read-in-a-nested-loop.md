# One more spill and a bigger frame: the original reads a global where the draft reads a local

Family: 4.9

**Symptom:** same instructions almost everywhere, but the original's frame is 8 bytes bigger, it keeps a local the
draft spills in a callee-saved register for the whole function, and an inner loop's test loads a value with
`ldrsh` through a GOT pointer kept on the stack, where ours tests a register.

**Try:** check what the test really reads before blaming the allocator: `anno.py` shows which global the stack slot
holds. `CStreaming::StreamZoneModels_Gangs` (#65) tests `ms_loadedGangs & (1<<GangLoop)` (the draft had
`requiredGangCars`), as `if (GangLoop != i) { if (ms_loadedGangs & (1<<GangLoop)) { ... } }` (lines 5725 and 5727
at depths 7 and 8; the condition starts at tabs+5); with it the function matches. Its sibling test
`ToBeRemovedMI == ...GetMember(A)` had its operands the other way round (`cmp r4, r0`; columns 26 and 66).
