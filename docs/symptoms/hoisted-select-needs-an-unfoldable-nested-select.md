# A loop-invariant 4/0 select hoisted before the loop

Family: 4.8

**Symptom:** the original computes a flag value before a loop (`movs r1, #4; cmp r0, #2; it eq; moveq r1, #0`,
spilled) and ors it in under a per-iteration test (`it eq; orreq r4, r0`); ours tests both conditions inside the
loop (`and` of the two compares lowered as two conditional moves).

**Try:** InstCombine folds `select(C0, select(C1, 4, 0), 0)` into `select(C0 & C1, 4, 0)` (InstCombineSelect.cpp,
`select(C0, select(C1, a, b), b)`) before LICM can hoist the inner select, whatever the `if`/`&&`/ternary spelling,
and `<< 2`/`* 4` give a `zext`/`lsl` instead of a select. The fold needs the inner select's false value to equal
the outer one; an inner select whose 0 is on the other side (`!b ? 0 : 4`) survives and is hoisted.
`CBike::PreRender`'s front skid-smoke flag matched as `if (i == 0) nWheelParticleFlags |= !bDoFrontSkidSmoke ? 0
: 4;`, marked FAKEMATCH (#1046): the code fits, the spelling is unconfirmed.
