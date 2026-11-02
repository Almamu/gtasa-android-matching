# One assignment per break keeps a conditional call branched

Family: 4.2

**Symptom:** in a loop's failure path (`if (p) p(x); error = TRUE; break;`), ours if-converts the call
(`cmp; itt ne; movne; blxne`) where the original branches around it (`cbz r1, join; mov; blx`). The join block computes
a value used after the loop (`ldr numNodes; subs r0, r1, r6`) at line 0 in the original (column of the statement
before), while ours gives it the line of a statement after the loop; that variable's location list lacks the value.

**Try:** assign the value in each failure path before its `break` (`doneNodes = pipeline->numNodes - 1 - i;` in both
init failures) instead of once after the loop. BranchFolding merges the copies into the line-0 join, and at
if-conversion time the call block still falls into its own copy, so it stays a branch. It also fixed a flag's
location list (`error`: `=0 =1` instead of four ranges). `RxLockedPipeUnlock` (p2define).
