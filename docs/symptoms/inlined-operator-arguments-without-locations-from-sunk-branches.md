# An inlined operator's reference arguments without locations: one call per branch, sunk

Family: 4.11

**Symptom:** `tools/dwcmp.py --inlined` shows an inlined `operator-(const CVector &v1, const CVector &v2)` whose
`v1` and `v2` have no location (`-`) in the original, while ours has them in `r0`. The draft writes the subtraction
once, on a `?:` (`v = (pEnt ? pEnt->GetPosition() : *pPosn) - vecStart;`), and the code is the same (a pointer select,
then one subtraction).

**Try:** the line table around the call: in `CWeapon::FireProjectile` the original has the `pTargetEnt` test on one
line (`2074:8`), `GetPosition()` on the next and the one inlined `operator-` two lines further (`2077`). That is
`if (pEnt) v = pEnt->GetPosition() - vecStart; else v = *pPosn - vecStart;`: SimplifyCFG sinks the two
subtractions into one, keeps the second call's line, and the arguments' `dbg.value`s stay behind in the branches. With
the if/else both sites' locations matched (the bytes were the same either way). Wrapping the `?:` in a `CVector(...)`
temporary drops `v1`'s location but not `v2`'s.
