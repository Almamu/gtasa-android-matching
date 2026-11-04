# A phi with no local: both arms assign a member, then a compound assignment

Family: 4.3

**Symptom:** after an `if`/`else`, the original multiplies a phi: one arm computes a value, the other jumps straight
to the join with a value already loaded, and the `fmul` and the store share one column on `=`. The DWARF has no local
for the phi. Ours, with `x *= ...` in each arm, puts the multiply earlier (a `madd` for the address moves past it).

**Try:** assign the member in both arms and finish with a compound assignment, as the column shows:
`pVehicle->m_fAirResistance = 0.5f * drag / 1000.0f;`, `else ... = drag;`, then `pVehicle->m_fAirResistance *=
temp_float;`. The dead stores go, and the load forwards into the phi. script11.cpp's case 2187. A chain
`a = b = c = 0.0f;` is the same kind of reading: a merged `stur xzr` on the second `=`'s column, then the last store on
the first's (`CEscalator::AddThisOne`'s translation).
