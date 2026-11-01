# A loop's hoisted constants in another order: a statement outside the block it belongs in

Family: 4.5

**Symptom:** a big loop whose preheader loads the same float constants as the original's (`vldr s16..s31`), but one
of them (`70.0`) is hoisted early in ours and last in the original, so the callee-saved `s` registers come out
permuted and the register allocation of the whole body differs (`this`, the loop counter and a spilled local in other
registers; `idiff` ratio stuck at 0.81, "register allocation only"). MachineLICM hoists in a depth-first walk of the
dominator tree: a constant hoisted last sits in a block the walk reaches last, deeper than ours.

**Try:** read the statement's depth from the line table's columns (`tools/lines.py --cols`): in
`CMenuManager::DrawStandardMenus` the `if (pMainString) Y += ...` and `if (... m_nAction == 32) Y += 70.0f;` were
written after the loop body's big `if (m_nAction != 1 && m_szName[0])`, but their columns put them at depth 3,
inside it. Moving them in gave the original's preheader exactly (same constants, same `s` registers) and was a logic
fix too (an entry with an empty name and action 32 no longer adds 70).
