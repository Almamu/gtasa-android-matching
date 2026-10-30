# MIN/MAX macro: select chain or vmin depending on the operand

Family: 4.6

**Symptom:** the original clamps with a chain of `vcmpe`/`it`/`vmov` selects where ours has `vminnm`-style
`vmin`/`vmax` (or the reverse), for the same `MAX(lo, MIN(x, hi))`.

**Try:** look at what the macro is applied to. On a member (`pHeli->m_fYawControl = MAX(-1.0f, MIN(pHeli->m_fYawControl,
1.0f))`) or a non-trivial expression (`MAX(0.0f, MIN(1.0f, Diff / 10.0f))`) the original's selects came out; on a
plain local the same macro gave `vmin`/`vmax` (`CCarCtrl`'s heli and plane steering). The argument order shows in the
conditions: `MAX(lo, MIN(x, hi))` gives `lt`/`lt`, `MAX(MIN(x, hi), lo)` gives `le`. `(MIN(1.0f, ABS(x)) * 20.0f)`
needed its parentheses for the select (`SteerAICarWithPhysics`).
