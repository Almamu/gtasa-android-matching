# A case block jumps into another case's phi block

Family: 4.1

**Symptom:** In the original, one case of a `tbb` switch only sets a constant (`vmov.f32 s2, s26`) and falls or
branches into another case's block. That block copies the value out (`vmov.f32 s0, s2`) before the shared code, and
the other case's constant is set before the `tbb`. So the IR had a phi in the second case's block: case A's block
branches to case B's block, and case B comes straight from the switch. Ours gives every case its own copies, sunk into
one block with four-way phis, and BranchFolder tail-merges them. Reordering the case labels doesn't change it.

**Try:** First prove the shape with IR surgery: add the extra block and its phi to the `-S -emit-llvm -Xclang
-emit-llvm-uselists` output, drop the `uselistorder` lines it breaks, and compile with `-x ir -Xclang
-disable-llvm-optzns`. Then find source that makes the inner selection fold into the outer switch
(`FoldValueComparisonIntoPredecessors`). An `if (i == 0)` inside the grouped `case 0: case 1:` doesn't fold. With
an `int16` `i`, InstCombine shrinks the compare to `i16` while the switch is on the `i32` `sext`, and the next
SimplifyCFG turns the diamond into a select. A nested `switch (i)` with three or more successors keeps the `i32` value
and folds. The fold appends the inner cases after the outer ones, and removing a case moves the last one into its
slot, so the case order changes too. Also check the location lists (`tools/dwcmp.py --loclists`): if a named local
holds the constant in the nested form, the original's list shows it. In `CBike::SetupSuspensionLines` the nested
switch gave the shape but put a `0.25f` range in `fYOffset`, which the original doesn't have, so it stays
non-matching (2026-11-02).
