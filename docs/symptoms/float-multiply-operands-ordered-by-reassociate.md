# A float multiply's operands swapped by Reassociate's ranks, not by InstCombine

Family: 4.6

**Symptom:** the three `vmul`s of an inlined `CVector * float` (`f * v.x` in the header) come out as `vmul s2, s0, s8`
(scalar first) in ours and `vmul s2, s8, s0` (component first) in the original, with the scalar a division
(`colPoint.GetNormal() * (-fImpulseMagnitudeB / MassMultB)` in `CPhysical::ApplyCollision(CPhysical*)` and
`ApplySoftCollision(CPhysical*)`). The source text is the line table's (the `/` at its column), and the other vector
on the line before keeps the scalar-first order in both.

**Try:** `-mllvm -print-after-all -mllvm -filter-print-funcs=...` and follow the `fmul`s: with only `nnan ninf`
flags InstCombine leaves them alone, but Reassociate's `canonicalizeOperands` still orders every commutative
instruction by rank (a non-movable instruction such as a load ranks as its block, others as their highest operand
plus one; negations don't count). So the order says which operand was defined later when Reassociate ran: here the
division outranked the normal's loads, which EarlyCSE had shared with the line before. Unresolved for these two: a
shape that reloads the normal later or ranks the division lower would give the original's order.
