# A zeroed member's row at the statement's start column is a call or a macro

Family: 4.11

**Symptom:** A constructor matches only with one member's zeroing moved away from where the line table puts it
(marked FAKEMATCH), and its row in the original sits at the start of a statement (column 2 after one tab), while the
neighbouring member assignments' rows sit at their `=`.

**Try:** Write the whole constructor in the line table's order first (here `SetUsesCollision(true)` at line 135, in
the middle, and `m_pMat->SetUnity()` where `GetMatrix()` left an inlined call the original lacks); once the order is the
original's, the member goes back to its own line. A merged zeroing row at the statement's start comes from a call or
a macro (`memset(&m_AttachQuat, 0, sizeof(m_AttachQuat))`), not from member assignments, whose rows are at the `=`;
the DWARF can't tell a memset from a macro. A local whose lexical block covers the whole body (`loop` at line 96) is
declared at the top, not in the `for`. `CPhysical::CPhysical` (Physical.cpp).
