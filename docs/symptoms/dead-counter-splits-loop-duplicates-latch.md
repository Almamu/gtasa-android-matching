# A dead counter in a loop duplicates its latch

Family: 4.5

**Symptom:** the original has two (or more) copies of a loop's latch (for a `while (p = Next())` loop, two copies of
the `Next()` call, each jumping back to the header), one taken by some paths through the body and one by the others;
ours has a single latch, and the body's blocks are placed differently (the header at the bottom in the original).
The DWARF lists a local that has no code at all (an `int` with `DW_AT_const_value (0)`, maybe an unused array).

**Try:** give the dead local its use back: a counter incremented on some paths (`nArray[nCount++] = ndx;`). Its
phi in the loop header takes itself as the incoming value on the other backedges, so LoopSimplify separates the
loop into two nested loops, each with its own latch; the counter and the array go away later, the second latch
stays. `CTouchInterface::LoadFromFile` (the unused `nWidgetPositions` and `nWidgetPositionsArray`).
