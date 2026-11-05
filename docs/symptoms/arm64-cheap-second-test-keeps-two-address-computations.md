# A cheap second test keeps two equal address computations apart

Family: 4.2

**Symptom:** arm64 only, a few bytes short: the original computes the same `this + slot * 32` (an `add x8, x19, x8,
lsl #5`) twice, once for a type test and again for a nested test of another member, where ours reuses the first.
`CPed::AddWeaponModel`: line 6260's `&&` at column 52 sits after `pWeapon->GetWeaponType()==WEAPONTYPE_MOLOTOV`, and
line 6262's `if (pWeapon->m_pWeaponFxSys == NULL)` is a nested `if` one tab deeper.

**Try:** the expensive test first and the cheap one (`weaponId == 344`) second, the next test as a nested `if`.
SimplifyCFG folds the cheap compare into the first test's block (`and i1`), ISel splits the `and` into two branches
again, and the address computation lands in a block that isn't an immediate predecessor of the nested test's, so
MachineCSE's rule for cheap instructions keeps both copies; MachineSink then moves the first next to its load.
