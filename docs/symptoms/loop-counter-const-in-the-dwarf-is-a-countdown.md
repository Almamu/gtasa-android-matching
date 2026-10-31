# A loop counter the DWARF lists as a constant is a countdown

Family: 4.5

**Symptom:** a loop over a fixed number of lists counts with a register that LSR rewrote (`rsb r0, r10, #0`,
`adds r0, #1`, `cmp r0, #1`), and a `continue` path keeps counting without advancing the list pointer. Ours, a
`for (i = 0; i < 5; i++)`, exits the loop on that path instead (the same size, other branches). The DWARF lists the
counter with `DW_AT_const_value 5` (`tools/locals.py`: `local i: int32 = const 5`): only the initial value's
`DBG_VALUE` survived, so the source started it at 5. The loop line's columns fit `\twhile(i--)` (`i` and `--`).

**Try:** `int32 i = 5; ... while (i--) { if (*ppList) { pNode = (*ppList)->GetHeadPtr(); ppList++; ... } }`.
`CRenderer::ScanSectorList_ListModelsVisible` (Renderer.cpp) matched; the pointer is advanced only inside the `if`,
on its own line (`ppPtrListArray++` at column 18, three tabs).
