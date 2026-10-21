**Symptom:** a `switch` that only sets a variable compiles to the same compares and the same case blocks, but ours
hoists the most common case's value above the compares (`mov.w ip, #2` before `cmp`) and lays the blocks out in
another order; the original has one `mov; b` block per case.

**Try:** reorder the case labels. `CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors` matched with the
cases written `-1`, `425`, then `407`/`508`, and the `default` last; the other orders (and an if-chain) didn't.

A switch whose cases call functions can show the same thing in its compare order (ours `cmp #3`, `#2`, `#1`, the
original `#1`, `#2`, `#3`): `CFileLoader::LoadCollisionFile` matched with an explicit `case 0:` written first instead
of `default:` for the remaining value.
