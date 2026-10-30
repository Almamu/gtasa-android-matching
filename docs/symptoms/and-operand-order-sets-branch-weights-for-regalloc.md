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
