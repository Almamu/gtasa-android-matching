# A loop whose updates sit at argument columns was tail recursion

Family: 4.11

**Symptom:** A search loop is one instruction off, and the original's "loop" has none of a loop's lines: the test is
an `if` (`tools/lines.py --cols` shows it at the `if`'s column), the body is indented one level less than a loop's,
and the two index updates sit far to the right (columns 43, 55 and 67 on their lines).

**Try:** Count the columns against a call: those are the arguments of a `return f(...)`, which tail recursion
elimination turned into the loop (`return BinarySearch(hash_key, pBuffer, StartIndex, MiddleIndex - 1);`). The DWARF's
locals help: `CKeyArray::BinarySearch` (#1908) has `CompareResult` with no location, an `int` difference only tested
against 0. Where each `return` sits still counts: with the found case's `return` after the `if`/`else` chain, its
block falls through into the shared return on arm64 and the latch has a `b` to it; with the `return` in the first
arm, the latch ended in a `ret` of its own (armv7 matched both ways).
