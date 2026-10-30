# Compare columns give a condition's operand order

Family: 4.11

**Symptom:** a one-line `&&`/`||` condition compiles to the right tests in the wrong order, or the compiler merges two
flag tests the original keeps apart (or the reverse), and permuting the operands by hand is slow because several
orders compile alike.

**Try:** read the column of each compare in the original (`llvm-dwarfdump --lookup=ADDR lib/armeabi-v7a/libGTASA.so`
for one instruction, or `llvm-symbolizer --output-style=JSON` over a range): the operands' columns give their order
in the source even when clang tests them in another order. `CAutomobile::SetDoorDamage` (Status at column 29, DoorID
at 53), `ProcessBuoyancy` (`GetUp().z > -0.5f` before `fBuoyancyFraction < 0.6f`), `PreRender`'s exhaust test
(`bEngineOn && !(mFlags & MF_NO_EXHAUST) && speed && flags`: the handling flag is written second though tested last),
and three conditions of `VehicleDamage` all matched or got closer that way.
