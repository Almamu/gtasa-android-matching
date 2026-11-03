# A separate if instead of an else blocks the hoist

Family: 4.2

**Symptom:** both arms of an `if (x == 0) {...} else {...}` start with the same array element
(`ms_channel[ch].status` is tested in one arm and stored in the other). Ours computes the element's address once,
above the branch. The original computes it again in the else block. The else block's stores also come out in
another order, and so do the compares before the `if`. With the `else` arm's statements in the line table's order,
SimplifyCFG's `HoistThenElseCodeToIf` moves the shared `load ch; GEP` above the branch. In the other order the
first instructions differ, but the stores then contradict the line table.

**Try:** write the else arm as its own `if (x != 0)` after the then block, or as `else if (x != 0)`. The test folds
away and leaves no code, but at the first SimplifyCFG the error block either follows a join or starts with a load of
`x`, so nothing is hoisted. Check that the line table has a gap with no rows before the arm's first row.
`CStreaming::ProcessLoadingChannel` (streaming.cpp) matched with `if (status != 0) { status = ERROR; error = status;
... }` after `if (status == 0) {...}`, which also put the error stores back in the original's order.
