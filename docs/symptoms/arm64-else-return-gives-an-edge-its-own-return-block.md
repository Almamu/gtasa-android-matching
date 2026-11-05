# `else return false;` gives an edge its own return block

Family: 4.2

**Symptom:** a path that ends in `return false` only because a later test fails (a null pointer the later `if (p &&
...)` tests again): the original's edge is `cbnz x0, ...` then `b` straight to the epilogue (its `mov w0, wzr` removed
by AArch64RedundantCopyElimination, since x0 is known zero there), ours branches to another path's `mov w0, wzr`
block (tail-merged), 4 bytes off in one branch.

**Try:** return on that path explicitly. `CTaskSimpleGangDriveBy::ManageAnim` (TaskAttack.cpp) matched with `else
return false;` after `if (m_nRequiredAnim != ANIM_STD_NUM || m_pAnim) { ... }` (line 8501, free between the block's
closing brace and the final test on 8502), which sends the edge to the return block directly instead of through the
final test's shared false block. A `bool bReturn` set in the final `if` matches too, but the DWARF has no such local;
`if (m_pAnim == NULL) return false;` before the final test matches but contradicts its line (one line, `&&` at
column 13).
