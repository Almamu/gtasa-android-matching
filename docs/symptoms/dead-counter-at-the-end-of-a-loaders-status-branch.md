# A loader loop's latch phis and "end" test block swapped: a dead counter at the end of the status branch

Family: 4.5

**Symptom:** a `LoadLine` loop with `if(status == LOADING_NOTHING) {...} else { if(end) ... else switch(status) {...} }`,
same size as the original or 4 bytes off: two latch copies (`status` and `pathNode`) in the other order, the "end"
test's last compare placed at the loop's top instead of before the latch, the `'\0'`/`'#'` test as `cbz` where the
original if-converts it (`cmp #0; it ne; cmpne #0x23`). No order of the phis in IR surgery fixes it all; the DWARF
lists a constant local the function never uses (`lineNum`, const 0).

**Try:** `lineNum++;` at the end of the `else` branch (after the inner if/else) or at the end of the case before its
`break`: InstCombine deletes it, but until SimplifyCFG folds the block it keeps a join that every handled line passes
through, which changes the CFG passes' decisions. After the switch inside the inner `else`, at the top of the loop
body or at its very end (where `CTaskSimpleFight::LoadMeleeData`'s dead `lineNo++` sits, chunk #138) it doesn't match.
`CFileLoader::ReloadPaths` (#137). In `LoadScene` any dead statement after the switch does it (`pEntity = NULL;`,
`pLine = NULL;`, a counter), all with the original's DWARF; its DWARF has no unused local, so the statement there is a
FAKEMATCH (#1142).
