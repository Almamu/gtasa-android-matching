# A loop's back branch on a closing brace's column is a do-while

Family: 4.11

**Symptom:** a loop's test and back branch sit on a line by themselves at a statement's column one level
shallower than the body (`149:13` with the body at column 17), between the body's lines and the code after the
loop; ours, written as `for (;;)` with `if (...) break;` at the end, puts them at the `if`'s condition one level
deeper.

**Try:** a do-while: clang gives its condition's branch the location of the body's closing brace (`}` then
`while (l <= r);`), so the column is the loop's own depth. In `_repartition` (p2resort.cpp) all three loops
(149:13, 176:9, 182:5) and in `_rx_rxRadixExchangeSort` the min-key search (278:13, with the decrement in
`while (i--)` on the next line at 279:20) are do-whiles; the code matched either way here, so the columns are what
decide it.
