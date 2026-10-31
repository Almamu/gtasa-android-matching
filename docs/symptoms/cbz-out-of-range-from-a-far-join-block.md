# `cmp #0; beq` instead of `cbz` because the join block sits far away

Family: 4.2

**Symptom:** a function a few bytes short: one null test is `cbz` in ours and `cmp rN, #0; beq` in the original,
and the original has an extra two-instruction block (`movs r6, #0; b <end>`) elsewhere, identical to the tail of the
block ours' `cbz` jumps into (`bl ...; movs r6, #0; b <end>`). No `DBG_VALUE` sits between the compare and the branch.

**Try:** it's block placement, not debug info: the original placed the null path's join block more than 126 bytes
away (out of `cbz` range), so branch folding didn't merge it into the call block's identical tail. The placement
followed from the branch weights of the conditions around the shared code: in
`CTaskComplexKillCriminal::CreateNextSubTask` (TaskPolice.cpp) writing the "drive after the criminal" test as two
`else if`s with the same body (`crim in a car` / `pPed->m_pMyVehicle && dist > 625`), which clang tail-merges back
into one, instead of one `||` condition, moved the block and matched (the line table has the two tests on lines
1777 and 1788). Try separate `else if`s with repeated bodies where the original's tests sit on distant lines.
