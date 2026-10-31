# `cmp #0; bne` instead of `cbnz` after a vector difference

Family: 4.4

**Symptom:** one `cbnz` in ours where the original has `cmp rN, #0; bne` (2 bytes longer), next to a 2D distance
computed from two positions; everything else identical.

**Try:** check which inlines the original's function has (`tools/dwcmp.py`, or `llvm-dwarfdump --name=MANGLED
--show-children` on both). `CPlayerPed::FindWeaponLockOnTarget` inlines no `operator-(const CVector &, const
CVector &)`: the line table puts the `vsub`s on the function's own line. Writing the difference per component,
`CVector2D vec2DPedDistance(target->GetPosition().x - GetPosition().x, target->GetPosition().y -
GetPosition().y);`, instead of `= target->GetPosition() - GetPosition();`, changes the debug values around the test
(`cbz-blocked-by-a-dbg-value.md`) and gives the original's `cmp`/`bne`: the function matches.
