# A constant assignment at the head of an else block keeps an if a branch

Family: 4.2

**Symptom:** an `if (a) x = 0; else if (b) x = 1; else x = 2;` chain is all selects in ours, while the original keeps
the first test a branch (the second still a select, `movs rN, #2; cmp; it eq; moveq rN, #1`).
`-mllvm -phi-node-folding-threshold=1` reproduces the original, so its else block costs one more at the
module-level SimplifyCFG (before inlining). In ours, `FoldBranchToCommonDest` on the else block's unconditional
branch CSEs its leading `or iDoor, 2` with the first test's identical `or` (`checkCSEInPredecessor`). It only removes
instructions before the first compare, and gives up at anything else, a `dbg.value` included. So the block costs
2 (icmp + select) and `FoldTwoEntryPHINode` folds it at the default threshold of 2. Check the variable's location list
(`llvm-dwarfdump --name=x`): a leading `DW_OP_consts 2` entry starting right after the select's `movs` says the
original assigned the default before the test.

**Try:** assign the default at the head of the else block, before the test: `else { x = 2; if (b) x = 1; }`. The
`dbg.value(2)` stops the CSE, the block costs 3 and the first test stays a branch
(`CCarEnterExit::GetPositionToOpenCarDoor`'s iOffsetType, TaskCarUtils.cpp, 904 -> 908 bytes; the location list then
matches). A default at the declaration doesn't help: its `dbg.value` sits in the dominating block.
