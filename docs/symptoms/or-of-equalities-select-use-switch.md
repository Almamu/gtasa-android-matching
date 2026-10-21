**Symptom:** the original tests one value against several constants with a chain of `cmp`/`beq` and separate blocks
(two values sharing a block); ours turns `if (t == A || t == B) ... else if (t == C) ... else ...` into `it`/`cmpne`
and float selects (`vmoveq`).

**Try:** a `switch` with the shared values as stacked cases (`Fx_c::AddWheelSand` and `AddWheelDust`, on
`GetVehicleType()`).
