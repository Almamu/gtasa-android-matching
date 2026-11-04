# A sunk operand keeps an `&&` chain's first test out of the merged `or`, which flips a layout tie

Family: 4.2

**Symptom:** A long `if (a && b && c ...)` chain is laid out with its shared fail block inline after the first test
(the chain out of line), where the original has the chain inline. `-debug-only=block-placement` shows the fail block
winning a 50/50 "CFG break" tie at the first test. In the optimised IR the first test is its own `br` and the other
terms are one `or` tree.

**Mechanism:** the first InstCombine sinks the second term's operand computation (here `temp_float3 += 0.01`:
`fpext`/`fadd`/`fptrunc`, single use, the `&&` block's only predecessor) into the second `&&` block. That block then
has three bonus instructions, and SimplifyCFG's `FoldBranchToCommonDest` (BonusInstThreshold 1) won't fold it into
the first test's block; the later terms still fold into it. The first test keeps a plain 50/50 branch, while a test
inside a merged `or` gets ISel's split probabilities (`FindMergedConditions`: 1/4, 1/6, 1/10...). With the first
test's probability at 1:3 (fail:chain) the tie in `hasBetterLayoutPredecessor` goes the other way. Block frequencies
are integers, `floor(freq * 8 / min)` over the whole function, and `BlockFrequency * BranchProbability` truncates,
so exact ties like this one are decided by rounding.

**Check:** a `!prof` edit on the first test's branch in the optimised IR, and a scan of the function's other
branches (`!prof` 20:12, 12:20 and 1:1 on each, codegen only): in `CRunningScript::ProcessCommands1400To1499`'s case
1456 (#1015) only case 1456's own branches flip it. The source that keeps the second term's operand in the first
block (so all eight terms merge) isn't known yet.

**Try:** corrected 2026-11-04: case 1456 didn't need all eight terms merged. The first test stays a 50/50 branch in the
source that matches; the tie went the original's way once the enclosing `if` had its arms swapped
(`inverted-if-decides-a-block-frequency-tie.md`). The mechanism above is still right, so try that first.
