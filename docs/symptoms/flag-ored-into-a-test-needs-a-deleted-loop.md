# A hoisted flag OR'd into a test: a loop the optimiser deletes in the other branch

Family: 4.2

**Symptom:** the original ORs a loop-invariant flag, computed once before an outer loop (`cmp r5, #8; movlo r0, #1`,
spilled), into a test inside it (`cmp; moveq; ldr flag; orrs; bne`), and the flag is the negated guard of the loop
that the test skips. Ours tests only the condition: SimplifyCFG merges the test with the loop's guard before GVN,
InstCombine inverts the guard (one use) into the same compare as an earlier early return, and GVN folds it to false.
There are lines with no code between the `if` and the loop in the line table.

**Try:** `if (cond) { for (...; j < n; ...) { } } else { for (...; j < n; ...) { ... } }`: an empty loop in the
branch that skips the work. LoopDeletion removes it only after the first merge chance, so the merge waits until after
GVN has made the guards of the sibling loops one compare; with more uses InstCombine keeps the `xor`, and it becomes
the hoisted flag. Its scope and variable go with it, so the DWARF doesn't show it. An empty branch, a `continue` or a
dead statement didn't. `Interior_c::Shop_FurnishAisles` (`InteriorShop.cpp`), where the then-branch's lines 502-508
have no rows.
