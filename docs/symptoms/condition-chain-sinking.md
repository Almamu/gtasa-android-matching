**Symptom:** values computed before a call are only used inside a later `if (a && b && c)`; the original sinks the
arithmetic into the guarded block and tests the conditions one branch each, ours keeps the arithmetic before the
call (more callee-saved registers) and tests two conditions in one block.

**Try:** the other orders of the `&&` operands. SimplifyCFG merges a cheap condition into its predecessor's block,
which stops the sinking; in `CLoadingScreen::RenderLoadingBar` the original's branch order (`> 100`, legal screen,
`< 0`) came from `!m_bLegalScreen && m_PercentLoaded >= 0.0f && m_PercentLoaded <= 100.0f`, not from the order the
branches appear in. A `double` literal in one compare also changes the merging, but it wasn't the answer here.

The same goes for a mixed `||`/`&&` chain whose blocks come out in another order: in
`CFileLoader::LoadObjectInstance(CFileObjectInstance *, const char *)` the original tests `quaty`, `quatx` and then the
flag, and matched with `(aaf.flags & 2) && quatx != 0.0f && quaty != 0.0f`; the source order of the tests (and a
32-bit `& 0x200` against the bitfield) didn't.
