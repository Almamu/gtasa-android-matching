# A bool call result tested with cmp #1 where the original uses cbz (or the reverse)

Family: 4.8

**Symptom:** a `bool` function's result is tested with `cmp r0, #1; bne` in ours and `cbz r0` in the original (or the
reverse), with the branch targets otherwise the same.

**Try:** the sense of the test as written: `if (!f()) A; else B;` gives `cbz`; `if (f() == true)` or a `&&` operand
gives `cmp #1`. `CTaskComplexLeaveCar::CreateFirstSubTask` (`IsPlayer`) and the first `IsRoomForPedToLeaveCar` test of
`CTaskComplexLeaveCar::CreateNextSubTask` matched as `if (!f())`; `CTaskComplexEnterCar::ControlSubTask`'s health test
as `if (!m_pTargetVehicle || !IsVehicleHealthy(..) || !IsPedHealthy(..)) { abort } else { ... }`, not with `&&`
(TaskCar.cpp). In the timed enter-car tasks' `MakeAbortable`, `cmp #1; bne` on a bool came from the bool being the
first operand of `if (b && (iPriority == ABORT_PRIORITY_URGENT || iPriority == ABORT_PRIORITY_IMMEDIATE))`.

The same operand order fixes a stored result: `CTaskComplexCopInCar::MakeAbortable` needs
`if (ret == true && pEvent)`, with `bool ret` inside the non-null-subtask block, as in the DWARF. The generated
code still checks `pEvent` first, then compares the result with 1. Writing `pEvent && ret == true` instead gave
138 bytes rather than 136 and previously needed an incorrect `int ret` workaround (#537).
