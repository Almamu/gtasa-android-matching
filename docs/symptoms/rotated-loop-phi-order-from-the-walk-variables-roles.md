# A loop's phi copies need a temporary: the other loop that shares the variables swaps their roles

Family: 4.9

**Symptom:** a walk `prev = curr; curr = next; next = Follow(curr, prev);` compiles to `mov r1, r4; mov r4, r0;
mov r2, r1` at its latch where the original has `mov r2, r4; mov r4, r0`; swapping the rotated loop header's two
phis (IR surgery) fixes it, but every declaration order of `next, curr, prev` that fixes this loop breaks a second
loop over the same variables (`tools/m2rorder.py --search` finds nothing either: both loops' phis come from the
same allocas, so their order can't differ).

**Try:** a different set of variables in the second loop. `RpTriStripMeshQuick` (bameshop.cpp) walks a strip forward
and then back; the backward walk is written with the roles swapped, `next = curr; curr = prev; prev = curr ?
Follow(curr, next) : NULL;` (no `next = prev;` before it, the line table has no row for one), declared
`*prev, *curr, *next`: the function matches and the DWARF's locals are unchanged.
