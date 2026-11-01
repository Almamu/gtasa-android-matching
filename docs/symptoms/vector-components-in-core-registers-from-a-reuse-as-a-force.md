# Every component of a speed vector lives in core registers: the local is also passed by value elsewhere

Family: 4.9

**Symptom:** a local `CVector` filled from a call's result (`vecSpeedA = GetSpeed(vecOffsetA)`) is read back with
`ldrd`/`ldr` into core registers, and every later use goes through `vmov sN, rM` (the `+=` of a moving component
converts back with `vmov rM, sN`); ours loads it with `vldr` and keeps it in `s` registers. Ours is hundreds of bytes
smaller in a big function (`vmov` 64 against 109 in `CPhysical::ApplyCollision(CPhysical*)`), with the float
arithmetic counts equal. The local has no location in the DWARF, so nothing there shows how else it is used.

**Try:** find where the original passes that local by value (an `[3 x i32]` load for a `CVector` argument): one such
use anywhere in the function gives the alloca's slices an integer type, for every path. In
`CPhysical::ApplyCollision(CPhysical*)` and `ApplySoftCollision(CPhysical*)` the ped/ped case's forces written into
`vecSpeedA`/`vecSpeedB` (`vecSpeedA = colPoint.GetNormal() * fImpulseMagnitudeA; ... ApplyMoveForce(vecSpeedA);`)
took the idiff ratio from 0.34 to 0.77 and from 0.48 to 0.58. An extra `ApplyFrictionForce(vecSpeedA, vecSpeedB)`
gives the same typing, so check the IR (`-S -emit-llvm`, the loads after the call) before guessing which use it is.
Unconfirmed which local the original reuses; the line table can't tell (`vecSpeedA` and `vecForceA` are both nine
characters).
