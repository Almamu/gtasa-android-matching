# Two cases' compares predicated (`itt ne`) where the original branches

Family: 4.1

**Symptom:** same size; in a switch's compare chain, the original has `cmp; beq X; movw; cmp; bne default` and
ours `cmp; itt ne; movwne; cmpne; bne default`, where both compared values go to one block `X` (two cases with the
same body). Other case orders give other sizes (136-142 bytes) or a select in an unrelated case.

**Try:** the case order. The two cases' blocks are separate IR blocks; the first branch folding (Control Flow
Optimizer, before the if-converter) merges two whole-block tails shorter than `tail-merge-size` only when one is the
other's layout neighbour or falls through into the common successor (`ProfitableToMerge` in the r15c tree's
`BranchFolding.cpp`). Merged, they form a triangle that the if-converter predicates (ARM's cost model always takes a
2-instruction block); kept apart, block placement merges them later and the branch stays. Trace it with
`-print-after-all -filter-print-funcs=...`: find the pass after which the second case block is gone, then
`-debug-only=ifcvt`. `CTaskComplexGoToPointAnyMeans::CreateNextSubTask` (TaskGoTo.cpp): 52 of the 720 orders of a
call per case match, all with FOLLOW_NODE_ROUTE first (as the line table's one simple case before ENTER_CAR's test
says) and none with the two FINISHED cases adjacent; the same order also keeps ENTER_CAR's `&&` from becoming a
select.
