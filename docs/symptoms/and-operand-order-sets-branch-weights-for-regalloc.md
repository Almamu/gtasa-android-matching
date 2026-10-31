# Same instructions, registers and spills differ everywhere: an `&&`'s operand order

Family: 4.2

**Symptom:** a big float function has every instruction of the original but other registers and spills throughout
(a constant in `s25` instead of `s27`, a value kept in a register the original spills) and another frame size
(0x48 against 0x50). Declaration orders and statement moves change nothing.

**Try:** the operand order of an `&&` whose other test is a cheap compare. With `SpeedDiff > 3.0f &&
GetVehicleType() == VEHICLE_TYPE_BMX` the two tests fold into one `and i1` and come back as two branches with other
probabilities; `GetVehicleType() == VEHICLE_TYPE_BMX && SpeedDiff > 3.0f` gave the original's block frequencies and
allocation in `CCarCtrl::SteerAICarWithPhysicsFollowPath` and `SteerPlayerWhilstCruising` (the line table puts the
`3.0` on a later line than the `if`). To find the branch: add `!prof` branch weights to each conditional branch of
the emitted IR in turn (extreme weights, both directions) and compile it with `-x ir -Xclang -disable-llvm-passes`;
only the guilty branch gives the match.

Also `CWeaponEffects::Render` (WeaponEffects.cpp): the original tests the target pointer first and predicates the
ammo load chain after it (`itttt ne` ... `it ne; cmpne`), where `pLockOnTarget && ammo` gives plain branches and
62.5% for the null check. The source has `p2ndPed->GetWeapon()->GetWeaponAmmoTotal() != 0 && pLockOnTarget` (the
null check's `cmp` sits on the `&&`'s column): SimplifyCFG folds the cheap pointer test into an `and i1` with the
load's test, ISel splits it pointer-first with 81%, so the if-converter predicates the load chain and every float
register in the function follows. Branch weights of 1:4 on that one branch matched the whole function first.
