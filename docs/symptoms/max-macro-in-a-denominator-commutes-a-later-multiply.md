# A clamp written as a macro commutes a later multiply

Family: 4.6

**Symptom:** everything matches but one `vmul` whose operands are the other way round (`vmul s2, s4, s2` against
`vmul s2, s2, s4`), on a value scaled in a later `if` (`fBuoyancyFraction *= X;`), where `fBuoyancyFraction` was
computed with a clamp, `BuoyancyForce.z / (m_fMass * 0.008f * CMaths::Max(CTimer::GetTimeStep(), 0.01f))`. Every
spelling of the scaling line gives the same order. The original's DWARF has no inlined `CMaths::Max` on that line
(it has one two lines down) and the line table gives the clamp's constant load and `vmax` one column.

**Try:** the macro, `MAX(CTimer::GetTimeStep(), 0.01f)`. It reads the time step twice and selects on a compare, so
the first value's Reassociate rank differs from the inline function's and the scaling multiply keeps the other
operand order. `CBike::ProcessBuoyancy` matched with it (and with the else's flag stores in their line order).
Check the DWARF's inlined `CMaths::Min`/`Max` against each clamp in a function (a script over
`llvm-dwarfdump --name=MANGLED --show-children` counting `DW_TAG_inlined_subroutine` origins in the original and in
ours shows them all at once).
