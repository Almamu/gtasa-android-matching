# Loop condition terms merge or stay apart depending on their order

Family: 4.2

**Symptom:** a `while (a && b && c)` loop whose `a` and `c` test the same loaded value: the original keeps `a`
alone in the rotated loop's latch and tests `b` and `c` as two branches in the header (`c` at line 0); ours puts all
three in the header and InstCombine merges the two tests of the value into a range check (`addw #0x7ff; uxth; cmp
#0xffe`), a few bytes shorter. Nesting, parentheses and `data[0]` don't change it.

**Try:** the term order, read from the line table's columns: each `&&`'s branch carries that `&&`'s column, so the
column of the test that isn't on the loaded value says which `&&` it follows. The first SimplifyCFG works on the
alloca form, where a term folds into the previous term's block only if it costs at most one instruction besides the
compare: `dataSize > 1024` (one load) does, `*data < testVal` (two loads and a `sext`) doesn't. So `*data > -testVal
&& *data < testVal && dataSize > 1024` keeps the first test in a block of its own (the original), while `*data >
-testVal && dataSize > 1024 && *data < testVal` merges the first two and later the third (the range check), which is
what the original has in its *third* loop, where `dataSize > 1024` carries the first `&&`'s column. In
`LoadTask::TryLoadSound` (`AEMP3BankLoader.cpp`); its third loop also needed `end` to point at the last sample
(`data + (dataSize / 2 - 1)`, the load at the condition's first column) instead of indexing `end[-1]`.
