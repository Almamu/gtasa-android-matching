# A call before an `if`'s test with the then-arm's line was in both arms

Family: 4.2

**Symptom:** a virtual call runs before the `if`'s compare but carries a line below the `if` (its first arm's), the
function has no local for its result, and a nested `if` deeper in the else tests the result (`tbz w0`).

**Try:** call it at the start of both arms: SimplifyCFG hoists the identical calls into the branch block with the first
arm's location. `CTaskGoToVehicleAndLean::MakeAbortable`: `if (iPriority == ABORT_PRIORITY_IMMEDIATE) {
m_pSubTask->MakeAbortable(...); DoTidyUp(pPed); return true; } else { if (m_pSubTask->MakeAbortable(...)) {
DoTidyUp(pPed); return true; } else { return false; } }` (lines 3691, 3693, 3700 column 7, 3702, end at 3710).
