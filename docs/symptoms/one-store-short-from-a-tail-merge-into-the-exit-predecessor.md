# One instruction short: a store tail-merged into the block that falls into the exit

Family: 4.2

**Symptom:** the function is 2-4 bytes short with every instruction aligned except one: a block's last store
(`str r0, [r1]` before `b exit`) is missing and the block branches into the identical last instruction of another
block that also ends at the exit. `-debug-only=branchfolding` shows the merge in the first Control Flow Optimizer
run ("which has fall-through from BB#N", "Common tail length ... is 1", "Splitting BB#N, size 1"): before
placement, one of the two blocks sits right before the exit, and BranchFolder merges any common tail into the block
that falls through to the common successor.

**Try:** find out which block was the exit's layout predecessor in the original's IR order and why ours differs;
usually a branch written the other way round. `CPlane::DoPlaneGenerationAndRemoval`: case 1's
`CStreaming::RequestModel` line comes before the generation code in the line table, so the source is
`if (!CStreaming::HasModelLoaded(...)) RequestModel(...); else { ... }`; the else's last block (the
`GenPlane_LastTimeGenerated`/`GenPlane_Status` stores) then falls into the exit, and case 0's timer store stays
apart from the LaRiots block's. The draft's `if (HasModelLoaded) {...} else RequestModel` (a tail call, which can't
fall through) let BranchFolder move case 0's timer block before the exit and merge into it.
