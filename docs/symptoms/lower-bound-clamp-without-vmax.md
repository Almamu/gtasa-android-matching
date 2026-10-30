# Lower-bound clamp compiled as a compare and select, not `vmax`

Family: 4.6

**Symptom:** the original clamps a value from below with a bound chosen by a condition, as an `ite lt` pair
loading the two constants, then `vcmpe x, bound; it ge; vmovge bound, x` and an unconditional store. Ours gives a
`vmax.f32` (`CMaths::Max`, `MAX`, a ternary with `>=`, a local copy first), or a conditional store (`if (x < min) x =
min;` with the bound in a local).

**Try:** the clamp written in each arm of an `if` on the condition, against a constant, with the other store after
it: `if (m_iMoveState >= PEDMOVE_JOG) m_fTargetRadius = m_fTargetRadius < 1.0f ? 1.0f : m_fTargetRadius; else ...
0.5f ...; m_fSlowDownDistance = 0.0f;` (`CTaskComplexGoToPointAndStandStill`'s constructor, and the copies inlined
into its `Clone`). SimplifyCFG merges the two arms into one
compare against a selected constant; why ISel then doesn't form a `vmax` is **unconfirmed** (possibly the merged
compare loses its fast-math flags: compare the `-S -emit-llvm` output of both shapes). Writing the arms as
`x >= c ? x : c` or `c > x ? c : x` matches too; the bound in a single expression doesn't.
