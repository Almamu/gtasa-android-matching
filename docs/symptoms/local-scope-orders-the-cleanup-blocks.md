# A local's scope orders the return blocks

Family: 4.2

**Symptom:** an exit edge (here `numNodes <= 0` straight to `return stream;`) gets its own `mov r0, r4; b` block
in the middle of the function, where the original's branches into the copy after the last statement of the `if`
it skips. Only an extra `else { return stream; }` matches, which the line table has no room for. The optimised IR
of the two forms is the same but for the block order: the original's return-NULL block comes before the block with
the `if`'s last store.

**Try:** compare every local's scope with the DWARF (`tools/locals.py`, `tools/dwcmp.py --scopes`). A local
declared one block further out (`void *ptr;` at the top of `if (pHierarchy) {`, line 737, assigned later at
`ptr = RwMalloc(...)`, column 23, where ours had `void *ptr = RwMalloc(...)` in the inner `if`) changes the
lifetime cleanups the error returns inside that block go through, and with them the order of the blocks clang
emits and SimplifyCFG keeps. `HAnimRead` (`rphanim.cpp`) matched without the `else`. The member stores' order also
followed the line table (`parentFrame` at 742 before `numNodes` at 744), with no effect on the code.
