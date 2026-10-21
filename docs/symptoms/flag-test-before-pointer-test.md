**Symptom:** `if (pEvent && m_bFlag && ...)` branches on each test in ours, while the original loads the flags
byte early and merges the two tests (`cmp r6, #0; it ne; andsne r0, r0, #2; beq`), or the other way round: ours
merges two tests with `itt` and the original branches on each.

**Try:** swap the operands of the `&&` (`m_bDontInterrupt && pEvent && ...` in `CTaskSimpleAnim::MakeAbortable`,
`!(m_flags & 8) && !m_bRunInSequence` in `CTaskSimpleRunNamedAnim::StartAnim`).
