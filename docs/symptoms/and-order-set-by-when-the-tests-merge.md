# Two tests of an `&&` in the other order: decided by when they merge, not how they're spelled

Family: 4.2

**Symptom:** an `if (a && !flag)` compiles to the flag test first where the original tests `a` first (same
instructions, the second compare/branch on line 0), while every other test of the same flag is flag-first in both
binaries. Changing the condition's spelling alone does not fix it. `CCamera::CamControl`'s weapon-mode test
(original 9983).

**Try:** trace the two tests with `-print-after-all`. If the module-level SimplifyCFG folds them into one `and`
(FoldBranchToCommonDest), Reassociate orders it by rank (a phi from an earlier block ranks lower, so it goes first).
If they merge only after Early CSE, in the CGSCC SimplifyCFG, they come out as `or(a == 0, not flag)`.
Reassociate puts the flag first in this form too, but the following InstCombine puts the comparison before the NOT
(`getComplexity`: comparison 5, NOT 4). Look for an original source use that prevents the early fold, not just an
alternative spelling of the outer condition.

**Matched source:** CamControl needed both the outer `PretendPlayerInAGarage == false` and a missing inner
`if (!m_bPlayerIsInGarage || !PretendPlayerInAGarage)` around the weapon aiming block (original 10020). The inner
garage guard is redundant under the outer equality and eventually disappears. Neither changing the outer
spelling nor restoring the guard alone matches.

The first EarlyCSE shares the outer equality's trunc with the inner negation. The module InstCombine then makes
two identical `icmp eq i8 flag, 0` instructions: one controls the outer flag branch, the other feeds the inner
condition. There is no CSE pass before module SimplifyCFG. `FoldBranchToCommonDest` cannot speculate that block
because the preceding comparison has a user outside the block (`User->getParent() != BB`). The second EarlyCSE
later merges the comparisons, removes the redundant inner condition, and leaves the branches to form the late OR.

This removed the previous `AlwaysTrue()` FAKEMATCH (#1360). The original Windows compiler matches all 218
functions in Camera.o, and grafting and relinking the rebuilt object produces a whole-file byte-identical ARMv7
library. See [the investigation](../journal/2026-11-02-camcontrol-early-fold-investigation.md) for traces and rejected
candidates.
