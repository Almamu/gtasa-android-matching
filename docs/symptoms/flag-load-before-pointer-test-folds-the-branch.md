# A pointer test before a flag test gets the pointer heuristic and moves the whole allocation

Family: 4.2

**Symptom:** A big loop function is over by a hundred bytes or more, all of it in register allocation: `this` and the
hoisted constants in other registers, values spilled that the original keeps and the reverse, a cold block placed
elsewhere. The logic matches branch by branch. The entity test at the top of the loop body reads
`pEntity != this && pEntity->GetUsesCollision() && ...` and the original's code does the pointer compare first, with
the flag load predicated after it (`cmp; ittt ne; ldrne; andsne; beq`).

**Try:** Put the flag test first, `pEntity->GetUsesCollision() && pEntity != this && ...`. With the load first,
SimplifyCFG folds the cheap pointer compare into the load's block as one `or` branch, which has no heuristic, and ISel
splits it back pointer first. With the pointer compare first, the branch keeps BranchProbabilityInfo's pointer
heuristic (37.5% for `==`), the loop body is colder and the greedy allocator works through the ranges in another order.
The line table shows it: the original's `cmp` sits on the first `&&`'s column (4264:35), 26 characters into the
condition, which only the getter call fits. Found with a sweep that adds extreme `!prof` weights to each conditional
branch of the -O2 IR in turn (`tools/cc-debug.sh ... -S -emit-llvm -Xclang -emit-llvm-uselists`, then
`--c f.ll -x ir -Xclang -disable-llvm-optzns`; 310 compiles of a 5 KB function take 12 s in parallel): only this branch
at about 1:64 gave the original's size, and merging the two blocks by hand in the IR matched before the source did.
`CPhysical::ProcessCollisionSectorList` (Physical.cpp, 5392 to 5264 bytes). Its switch's cases also had to be in
descending order (case 1 before case 0): the IR order of the hoisted list addresses sets their spill slots.
