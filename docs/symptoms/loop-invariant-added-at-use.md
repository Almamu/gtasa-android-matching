**Symptom:** a loop's prologue loads its globals or increments its pointers in another order, while the loop body
is the same (and an inlined copy elsewhere may already match).

**Try:** move arithmetic on a hoisted local from its initialiser to its use in the loop:
`CHoldEffect::SetVertices` matched its inlined copy in `Draw` only with `float fNearScreenZ = CSprite2d::NearScreenZ;`
and `fNearScreenZ + 1.0f` at the store. Its out-of-line copy still increments its three pointers in another order
(`config/nonmatching.csv`).
