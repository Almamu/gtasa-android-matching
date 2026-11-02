# Translate stored after a reload when set member by member; one vector copy matches

Family: 4.3

**Symptom:** Right after `matNew.UpdateMatrix(...)` and before `SetMatrix(matNew)`, the original stores a matrix's
translate x/y with one `strd` and then the z it reloaded from the stack. Ours reloads z and stores it first, then
does the `strd`. Elsewhere, register moves around unrelated calls rotate the other way (`mov r5, r8; mov r8, sl`
against `mov r5, sl; mov sl, r8`), and the function is the same size.

**Try:** Copy the vector in one assignment, `matNew.GetTranslate() = vecOffset;`, instead of `.x = ...; .y = ...;
.z = ...;`. `CTaskUtilityLineUpPedWithCar::ProcessPed` (`Task/TaskCarUtils.cpp`, #1315) then matched, register
moves included. The opposite of the "copy it member by member" rows in §4.9: check both forms. `SetTranslateOnly`
and `SetTranslate` are 16 bytes longer here.
