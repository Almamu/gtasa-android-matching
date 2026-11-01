# A loop line with an advance's and a decrement's columns: both are in the while's condition

Family: 4.5

**Symptom:** an outer loop over elements keeps its pointer in a register where the original reloads it from its
stack slot at the top of each iteration (a 2-byte gap, one `ldr` moved from the latch to the header); the line
table puts the pointer's `add` (at the top of the body) and the count's `subs` (at the latch) on the loop's line,
at two columns (198:21 and 198:37), where ours has them on separate statements.

**Try:** both in the condition: `while (elements += elementSize, --numElements)`, which needs the caller to pass
the whole count (it was `numElements - 1` with a `for (; numElements > 0; numElements--)` and the advance in the
body). `_rx_rxRadixExchangeSort`'s inlined `_insertionsort` (p2resort.cpp) matches this way; the columns are
exactly those of `    while (elements += elementSize, --numElements)` (`+=` at 21, `--` at 37). Postfix
`numElements--` (946 bytes) and the advance in a `for`'s condition (940) don't.
