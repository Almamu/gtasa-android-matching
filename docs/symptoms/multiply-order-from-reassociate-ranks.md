# One of three vector-component multiplies has its operands the other way round

Family: 4.6

**Symptom:** a `float * CVector` (`operator*(float, const CVector &)`) whose three `vmul`s don't agree on operand order:
the original has `v.x * f`, `f * v.y`, `f * v.z`, ours `v.x * f`, `v.y * f`, `f * v.z`. Reassociate swaps an
operand pair when the right one ranks lower; loads rank by their position in the block and a product ranks one above
its highest operand, so the cut falls at a different component when the scalar is built from one more or one fewer
load before the vector's.

**Try:** the scalar's term order from the line table's columns: a column far to the right for the `CTimer` multiply
means it is the last factor. `CBmx::ProcessAI`'s sprint push matched as
`ApplyMoveForce(fBoostPercentage * 0.25f * m_fMass * 0.008f * CTimer::GetTimeStep() * GetMatrix().GetForward())`
instead of `CTimer::GetTimeStep() * (fBoostPercentage * ...) * GetMatrix().GetForward()`.
