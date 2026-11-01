# A test after a loop kept by an `&&` with a repeated guard

Family: 4.2

**Symptom:** the original tests a flag again after a loop that only runs when the flag is false (`cmp r4, #0` on
the value loaded before the loop, then the second loop or the end), and only the flag-true edge from the first test
jumps straight to the second loop; ours threads both edges (one test, one shared tail) and is ~100 bytes smaller,
with the second loop counting up instead of down.

**Try:** look at the second test's column: an `&&` column means a guard in front of it, e.g.
`if (renderPasses > 0 && m_bRadiosityStripCopyMode)` outside the block the first loop is in
(`CPostEffects::Radiosity`, && at column 23 of a one-tab line). Before GVN the first JumpThreading only threads a
branch on `icmp (load), C` through a partially redundant load; once SimplifyCFG has merged the guard and the flag into
one `and`, it can't, and GVN then sees the second test from both sides, so the loop-exit edge keeps its compare. The
guard must also not be the very `icmp` value of the enclosing `if`: SimplifyCFG threads a branch on the same condition
value through the join first (`SimplifyCondBranchToCondBranch` with `BlockIsSimpleEnoughToThreadThrough`). Radiosity
matched with the outer `if (renderPasses >= 1)` and the inner `renderPasses > 0` (InstCombine canonicalises both, but
after EarlyCSE, so they stay two instructions); a phi in the join used by the second loop (a variable assigned in
the first block) blocks the threading too.
