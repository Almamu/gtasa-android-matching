# `this` and an argument in each other's registers

Family: 4.9

**Symptom:** the same instructions, but `this` and `pPed` are in `r5`/`r4` where the original has `r4`/`r5`, all
through the function.

**Try:** look for a store whose block is reached from both sides of a test: the original's `beq` over a call landed
on `m_pAnim = NULL`, which was after the `if`, not inside it (`if (m_pAnim) m_pUtility->ProcessPed(...); m_pAnim =
NULL;` in `CTaskSimpleCarSlowBeDraggedOut::SetPedPosition`). The line table shows the store on a line after the
`if`'s closing brace.
