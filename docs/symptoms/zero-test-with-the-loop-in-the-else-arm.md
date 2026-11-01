# Loop induction variables swap registers: the loop is the else arm of a zero test

Family: 4.2

**Symptom:** a loop guarded by a count matches instruction for instruction but two induction variables take each
other's registers (a stride-4 and a stride-12 IV in r11/r9), and the regalloc trace shows nothing wrong with the
loop itself. The line table has the fallback statement (`m_nNoOfLines = 4`) on the line right after the test, and
the loop several lines further on.

**Try:** write the test the way the lines order the arms: `if (pColData->m_nNoOfLines == 0) pColData->m_nNoOfLines =
4; else { for (...) ... }` instead of `if (pColData->m_nNoOfLines) { for ... } else ... = 4;`
(`CBike::ProcessEntityCollision`, lines 4506-4507). The branches compile the same, but the blocks are created in the
other order and the allocator queues the IVs differently. The test's columns (`== 0` puts the member at the column
the load has) choose between `== 0` and `!`.
