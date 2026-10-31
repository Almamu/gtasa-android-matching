# A call argument's column gives the argument order

Family: 4.11

**Symptom:** ours and the original call `strcmp` with the same two pointers, but ours has one `mov` fewer (the
original moves the inner call's result to `r1` and the buffer to `r0`).

**Try:** read the inner call's column on its line: a call's column is where its callee's name starts, so
`strcmp(aTempName, CAnimManager::GetAnimGroupName(i))` puts the inner call at the buffer name's length plus two after
`strcmp(`. `CTaskSimpleFight::LoadMeleeData` (5213:30, with tabs counting one column) had the arguments the other way
round; the same reading gave its `*pLine == '#'` (the `||` at column 20) and the START_COMBO tests inside an `else`
block (column 7 at depth 3).
