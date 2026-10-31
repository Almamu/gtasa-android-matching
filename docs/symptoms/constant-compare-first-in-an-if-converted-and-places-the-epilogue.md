# The epilogue is laid out after the wrong block

Family: 4.2

**Symptom:** at the end of a function, ours places the epilogue straight after a tail-merged store block. A
post-loop `if (a == b && c == 1) x = K;` (if-converted to `itt eq`) then branches back to the epilogue. In the
original that block falls into the epilogue and the store block branches to it. Ours is 4 bytes longer. Moving the
IR blocks around changes nothing.

**Try:** the order of the `&&` operands. In `CTaskComplexWalkRoundBuildingAttempt::ComputeRoute`
(TaskCollisionResponse.cpp), `if (1 == m_iAttempts && iBlockedSides == iMaxBlockedSides)` matched. The original
still compares `iBlockedSides` first, but the branch weights and the layout follow the source order.
