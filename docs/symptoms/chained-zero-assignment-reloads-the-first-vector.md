# Two vectors zeroed with a NEON memset in the original, ours reloads one

Family: 4.3

**Symptom:** the original zeroes two adjacent member vectors with `vmov.i32 q8, #0`, a `vst1.32 {d16, d17}` and two
`str`s (a 24-byte memset); ours stores zeros into one vector, loads it back (`vldr d16, [fp, #0x6c]`) and stores that
into the other. The line table puts the memset on one statement, at the column of its first `=`.

**Try:** two assignments instead of a chained one: `m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);` rather than `m_vecMoveFriction = m_vecTurnFriction = CVector(...)`
(the chain copies from the second member's memory, which isn't forwarded before MemCpyOpt merges the stores).
`CPhysical::ProcessCollisionSectorList` (-48 bytes) and `ProcessCollisionSectorList_SimpleCar` (-12 bytes). Whether
the original wrote them on one line or two is unconfirmed (the merged stores keep the first one's line).
