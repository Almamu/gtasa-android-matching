# Sunk stores duplicated back into each arm, then merged again by the layout

Family: 4.2

**Symptom:** both arms of an `if`/`else` end in `str r0, [rX, #off]; b join` in the original, the stores with no line
row of their own (they continue the constructor call's row); ours shares one store between them (`b` to it), 4 bytes
short.

**Try:** the line-less stores are SimplifyCFG's sunk store (its merged location is empty) that early tail duplication
copied back into both arms; ours does the same, but then BranchFolder merges the copies again because one arm became
the layout predecessor of the code after the whole `if`/`else if`/`else` chain (it moves a block that can't fall
through in front of its successor). That depends on the chain's block order: check the line table's order of the
branch bodies. `CEventHandler::ComputeKnockOffBikeResponse` (#116): the dead branch (Die, line 5508) comes before the
alive one (5511-5535) in the source, so it's `else if (m_pPed->m_nHealth <= 0.0f) { dead } else { alive }`, not
`else if (m_nHealth > 0.0f) { alive } else { dead }`; then the drowning arms' stores stay apart.
