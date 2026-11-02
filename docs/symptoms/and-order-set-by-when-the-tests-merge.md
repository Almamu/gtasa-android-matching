# Two tests of an `&&` in the other order: decided by when they merge, not how they're spelled

Family: 4.2

**Symptom:** an `if (a && !flag)` compiles to the flag test first where the original tests `a` first (same
instructions, the second compare/branch on line 0), while every other test of the same flag is flag-first in both
binaries. No spelling changes it: parentheses, `== false`, ternaries, braces, redundant tests all give the same IR.
`CCamera::CamControl`'s weapon-mode test (original 9983).

**Try:** trace the two tests with `-print-after-all`. If the module-level SimplifyCFG folds them into one `and`
(FoldBranchToCommonDest), Reassociate orders it by rank (a phi from an earlier block ranks lower, so it goes first). If
they merge only after Early CSE, in the CGSCC SimplifyCFG, they come out as `or(a == 0, not flag)`, and InstCombine
keeps `a` first. So look for what blocked the early fold in the original: something between the tests that inlining
removes (an inline that leaves no code). Editing the final IR (swap the `and`'s operands, codegen only) confirms it
before searching the source.
