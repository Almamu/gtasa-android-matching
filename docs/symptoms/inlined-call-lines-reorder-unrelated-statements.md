# Register allocation off in a loop: compare the inlined calls' call lines

Family: 4.3

**Symptom:** a function differs only in register allocation, spills and what MachineLICM hoists (a constant kept in
a D register in the original, rematerialised in ours), with the same instructions otherwise.

**Try:** list the inlined calls' `DW_AT_call_line`s (`llvm-dwarfdump --name=F -c`) for the original and ours and
compare their order: statements that look independent (a `GetColModel` before a `DotProduct`, a
`DotSide = ABS(DotProduct(...))` assigned on its own line before an unrelated bike test, a `GetHeadPtr()` on the
pointer's declaration line) were in the wrong order. Reordering them changed the loop's IR and fixed the allocation
without touching any expression: `CCarCtrl::SlowCarDownForPedsSectorList` (0.863 to a match).
