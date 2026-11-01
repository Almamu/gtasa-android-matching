# A 0/1 register set on two paths and tested later, with no bool in the DWARF

Family: 4.8

**Symptom:** the original sets a register to `#0` on one path and `#1` after a call on another, spills it, and much
later tests it (`cmp #1; it eq; blxeq`). The DWARF has no local for it, and ours keeps the original value (`x + 1`)
and tests that instead.

**Try:** a condition the source tests twice, where the first test is a join of two paths that each know the answer:
jump threading/GVN replace the second test with a phi of constants. `CStreaming::ConvertBufferToObject` (#65):
`if (animBlockIndex == -1 || CAnimManager::GetAnimationBlock(animBlockIndex)->m_loaded) { if (animBlockIndex !=
-1) CAnimManager::AddAnimBlockRef(animBlockIndex); ... if (animBlockIndex != -1)
CAnimManager::RemoveAnimBlockRefWithoutDelete(animBlockIndex); ... } else { RemoveModel(index); ... return false; }`.
The line table agreed: the failure path's lines come after the whole success path, and the body is one tab deeper
than the draft had it.
