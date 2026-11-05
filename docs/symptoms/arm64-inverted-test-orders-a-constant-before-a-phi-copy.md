# A constant materialised before a phi copy: the test was the other way round

Family: 4.2

**Symptom:** `if (p->m_nNoOfLines) { loops } else { p->m_nNoOfLines = 6; }` with a counter set to 0 before the `if`:
arm64's original materialises the 6 (`mov w8, #6`) before the counter's phi copy (`mov w22, wzr`) in the `else` block,
ours the other way round; everything else matches. The original's line table puts the 6's store on the line right
after the test (744, 745) and the loops' `for` four lines later.

**Try:** `if (p->m_nNoOfLines == 0) p->m_nNoOfLines = 6; else { loops }`. The test's columns choose the spelling: the
`cbz` row sits on the condition's first column and the load on the member's, 10 apart in the original, which `== 0`
gives and `!p->...` (11 apart) doesn't. `CTrailer::ProcessEntityCollision`.
