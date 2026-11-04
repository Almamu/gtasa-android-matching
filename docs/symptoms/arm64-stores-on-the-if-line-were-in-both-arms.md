# Stores on the `if`'s line were in both arms

Family: 4.3

**Symptom:** after `fcmp`, arm64 stores one member, then `fcsel` and stores another, all on the `if`'s line (no row of
their own); ours stores the `if`/`else` result and the member assigned after it with one `stp` at line 0.

**Try:** both members assigned in both arms, in the order the stores come: SimplifyCFG sinks each pair into the join
(LLVM 5 gives sunk instructions no line, so they fall under the `if`'s row) and keeps the arms' order.
`CTaskComplexTrackEntity::CalcMoveRatio`: `{ m_targetBlendRatio = ratio; m_moveBlendRatio += 0.2f; } else {
m_moveBlendRatio = m_targetBlendRatio = ratio; }` (the `+=` from line 2299's column, the chained `else` from the line
count). See also `line-0-arithmetic-after-a-join-was-sunk-from-both-arms.md`.
