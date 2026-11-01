# An epilogue on a statement's line means the function has one return

Family: 4.11

**Symptom:** the code matches (or nearly), but the line table puts the original's epilogue (`add sp`, `pop`) on a
line before the function's closing brace with a statement's column (`341:5`), where ours has the brace's (`:1`).
The function has early exits (`if (bad args) return;`).

**Try:** one `return;`, at the end, and the early exits as an `if` whose branch does nothing (`if (a || b) { }
else { body }`; RenderWare's debug build probably raised an error there): clang's `EmitReturnBlock`
(`CodeGenFunction.cpp:246`) gives the `ret` the location of the only branch to the return block when there is one,
and the function's `}` otherwise; any other `return` statement adds a branch. `_rxSelectionSort` and
`_rx_rxRadixExchangeSort` (p2resort.cpp) end at 341:5 and 294:5 this way, with the code unchanged; the depth of the
statements after the test (232:13, `if` inside a block at depth 2) fits the `else` too. `if (!(a || b))` would also
have one return, but moves the `||` columns.
