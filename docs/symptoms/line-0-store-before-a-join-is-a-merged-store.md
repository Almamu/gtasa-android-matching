# A line-0 store in the join's layout predecessor is a merged store

Family: 4.2

**Symptom:** A few bytes short where several blocks store to the same field and then reach one test: the original
gives the stores' common tail (`strh`) to one block, ours to another, so a tail duplication further on is missing. The
original's constant for that store (`movs r0, #1`) has a line-0 row (`0:N`, the column of the row before it), where
ours has the assignment's line. `tools/cc-debug.sh ... -mllvm -debug-only=branchfolding` shows the choice:
`BranchFolder::TryTailMergeBlocks`, in its first run (Control Flow Optimizer, before block placement), favours the
join's layout predecessor (`PredBB`) for the common tail, and at that point the layout is the IR's block order.

**Try:** Edit the optimised IR first (`docs/decompiling.md` §5): move the store's block right before the join's block
and drop the store's `!dbg`. If that gives the original's bytes and its line-0 constant, the original's store came out
of a merge: in LLVM 5 `DILocation::getMergedLocation` keeps a location only when both copies' are identical, and the
merges that place a new block right before the join are SimplifyCFG's `SinkThenElseCodeToEnd` (identical stores at the
end of the join's unconditional predecessors, with at most one conditional predecessor: `SplitBlockPredecessors`
inserts `.sink.split` before the join) and InstCombine's `SimplifyStoreAtEndOfBlock` (a join with exactly two
predecessors that both store). So look for a second copy of the assignment on another line. `CPedStuckChecker::
TestPedStuck` (#1127): moving `else m_nStuck = 1;`'s block before the `m_nStuck == 0` test and dropping its `!dbg`
gives the original's 1972 bytes and its `0:8` row for `movs r0, #1`; the second copy isn't found yet (a `goto` to a
block after the chain stands in for it, a FAKEMATCH).
