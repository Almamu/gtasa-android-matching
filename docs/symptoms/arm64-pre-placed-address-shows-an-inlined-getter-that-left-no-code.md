# An address GVN's PRE computes early in one arm: an inlined getter whose body folded away

Family: 4.4

**Symptom:** arm64 only: a member's address (`add x20, x19, #0x8`, `&m_transform`), needed after an `if`/`else`
(by a loop's inlined `TransformIntoWorldSpace`) and computed in the `else` arm, is computed in the `then` arm before
its call (`Invert`) in the original, after the arm's last call (a destructor) in ours. Moving the `getelementptr`
there in the IR gives the original's bytes; no line row or DWARF entry explains it.

**Try:** the arm's direct member access through the class's inline getter: `Invert(GetMatrix(), matInv)` for
`Invert(*m_pMat, matInv)`. `GetMatrix()`'s `if (!m_pMat) { AllocateMatrix(); m_transform.UpdateMatrix(m_pMat); }`
uses `&m_transform` until the test folds (`m_pMat` is known non-null there), so that address is already available in
the arm where GVN would otherwise insert it at the end; the inlined getter leaves no instructions, so the DWARF has
no inlined-subroutine entry for it. `CEntity::GetIsBoundingBoxOnScreen` (Entity.cpp, #1850) matched with it on
arm64; armv7 is unchanged.
