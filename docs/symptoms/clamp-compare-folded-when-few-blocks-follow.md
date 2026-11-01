# A clamp compares x where the original compares the clamped value: count the blocks after it

Family: 4.6

**Symptom:** `MAX(lo, MIN(hi, x))` (the macros) matches in one place of a function and not in another: where it
doesn't, ours compares `x` with `lo` (`vcmpe s0, lo` before the selects) and the original compares the inner MIN
(`vmov s4, s0; it gt; vmovgt s4, hi; vcmpe s4, lo`), 4 bytes shorter. Every spelling of the clamp gives ours.

**Try:** count the IR blocks reachable from the inner MIN's merge block at the first InstCombine (the dump after
"Dead Argument Elimination" in `-print-after-all`). InstCombine folds `fcmp (phi K, x), lo` into the phi
(`FoldOpIntoPhi`) only when `isPotentiallyReachable` can show the compare's block doesn't reach the phi's input
block, and it gives up after 32 blocks (`lib/Analysis/CFG.cpp`, `Limit = 32`): with 31 blocks after the clamp it
folds, with 32 it doesn't. Early in a function the clamp has plenty after it (`CTaskSimpleSwim::ProcessControlInput`'s
torso clamp, line 2009, matched); near the end, one missing block in the code after it flips the fold. The dive clamp
(2054) matched once the code after the switch had its missing block: `fReturnRate`, whose location list is const 0.95
throughout, is `= 0.95f` and set by `if (... != JUMP && ... != DIVE) fReturnRate = 0.92f; else fReturnRate = 0.95f;`
(the redundant else is the block).
