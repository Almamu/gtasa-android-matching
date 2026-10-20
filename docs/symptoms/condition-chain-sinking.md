**Symptom:** values computed before a call are only used inside a later `if (a && b && c)`; the original sinks the
arithmetic into the guarded block and tests the conditions one branch each, ours keeps the arithmetic before the
call (more callee-saved registers) and tests two conditions in one block.

**Try:** the other orders of the `&&` operands. SimplifyCFG merges a cheap condition into its predecessor's block,
which stops the sinking; in `CLoadingScreen::RenderLoadingBar` the original's branch order (`> 100`, legal screen,
`< 0`) came from `!m_bLegalScreen && m_PercentLoaded >= 0.0f && m_PercentLoaded <= 100.0f`, not from the order the
branches appear in. A `double` literal in one compare also changes the merging, but it wasn't the answer here.
