# Unrolled loop's last iteration merges two subtractions

Family: 4.5

**Symptom:** a small loop that the original fully unrolled subtracts one of two values on two paths
(`if (Gap < CarWidth) break; Gap -= CarWidth;` or the same with `CarLength`). The first iterations match, but ours
ends the last one with `vmov.f32 s0, s21` / `vmov.f32 s0, s19` and one `vsub.f32` where the original has two
`vsub.f32` (4 bytes longer). In the original's line table only the last iteration's subtractions keep their lines.

**Try:** InstCombine folds the merge phi of the two `fsub`s into one `fsub` of a phi (`FoldPHIArgBinOpIntoPHI`)
before the loop is unrolled, so every copy carries the merged form. The original merged them only after
unrolling, where the last copy's successor (the loop exit, with several conditional predecessors) blocks it.
The natural loop shapes (break or else-break, a counter increment in each path, `x = x - a`) all fold. Peeling
the last iteration (`for (Num = 0; Num < 4; Num++) {...} if (Num == 4) {...}`) matched
`CRoadBlocks::CreateRoadBlockBetween2Points`, as a FAKEMATCH (#662).
