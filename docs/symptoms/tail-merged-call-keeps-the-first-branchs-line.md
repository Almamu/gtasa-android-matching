# A tail-merged call keeps the first branch's line

Family: 4.11

**Symptom:** both arms of an `if`/`else` end in the same call (or inlined setter) and the original has it once,
reached from both arms; written once after the `if`/`else` it comes out longer, written in both arms it matches but
looks like a workaround.

**Try:** read the call's line in the DWARF (`tools/locals.py` lists inlined calls with their lines). Branch folding
keeps one copy and drops the other's location, so a call written after the `if`/`else` has a line after both arms,
while a merged pair keeps a line inside the first arm. `CWorld::RemoveFallenPeds` (#637): the inlined `SetMoveSpeed`
is on line 4071, before the else arm's `Teleport` (4075), so both arms call it; `RemoveFallenCars` has its one call on
4118, after its `Teleport` (4116).
