# A pool lookup's null test done first but not jump-threaded: the `&&` has it as its second operand

Family: 4.2

**Symptom:** after an inlined `CPools::GetObjectPool().GetAt(...)` (which yields NULL on a free slot), the original's
null path sets the flag (`movs r5, #0; movs r1, #0`) and falls into the same `cmp r5, #0; beq` test as the found path,
then tests a global (`CWorld::Players[CWorld::PlayerInFocus].pPed`). Ours threads the NULL path straight to the end
and the two cases' shared tail is placed elsewhere.

**Try:** the other operand order, `if (CWorld::Players[CWorld::PlayerInFocus].pPed && pObject)`. The line table says
so: the pointer test sits at the column of the `pObject` written last (55) and the player test's columns come first.
SimplifyCFG merges the two cheap tests into one `and`, which jump threading can't resolve from the phi, and
instruction selection emits the `pObject` compare first. `CRunningScript::ProcessCommands2400To2499` case 2423
(#98); it also put case 2491's shared tail back in place.
