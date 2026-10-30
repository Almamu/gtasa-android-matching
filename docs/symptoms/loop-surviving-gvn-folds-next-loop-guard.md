# A dead loop that survives GVN folds the next loop's guard into an `&&`

Family: 4.5

**Symptom:** after an `if (a && b)` whose body is a loop, the original computes both operands into registers and
keeps them as a value (`movne r1, #1` ... `ands r1, r2`), folds the loop's `0 < n` guard into the same branch
(`cmp r3, #0; it ne; cmpne r1, #0; beq`) and selects the value forwarded past it (`mov r2, r3; it ne; movne r2,
#0`). Ours tests each operand and the guard with its own branch, and the register allocation of the whole function
differs. A loop before the `if` (its counter is in the DWARF) left only its bound's load.

**Try:** give that earlier loop a body that writes memory (here a no-op endian swap through the `swapOffsets` array).
It then survives until GVN, which CSEs the later guard's compare with its own, so the guard block is empty and
SimplifyCFG merges it into the `&&` with a select. An empty body (or one only adding to a pointer) is deleted
before GVN and the guard keeps its own compare. `_rpGeometryNativeRead` (native.cpp, the loop at line 438; its exact
body is unknown, FAKEMATCH).
