# `ands` and an index computed before a range check: the flag test comes first in the source

Family: 4.2

**Symptom:** a loop condition tests a range (`subs; cmp #N; bhi`) and then a flag of `array[index]`. The original
computes `index * 5` *before* the range check and tests the flag with `ands rX, rX, #mask` (a result nobody uses);
ours computes the address after the range check and uses `tst`. The original's function is also a few bytes off.

**Try:** write the flag test first. `ands` instead of `tst` means the `and` and the compare were selected in
different blocks: the flag's load and `and` sat in the block *before* the range check, and MachineSink only moved
the load down. That happens when the cheap range check is the second operand of `&&`: SimplifyCFG speculates it into
the first operand's block, and CodeGenPrepare splits the branch again with the range check first. In
`CStreaming::RequestModelStream` (#65) the loop is `while (!ms_aInfoForModel[index].IsFlagSet(...) && index >=
RESOURCE_ID_IFP && index < RESOURCE_ID_RRR && !AreAnimsUsedByRequestedModels(...))` (the `IsFlagSet` is inlined at
the `while`'s line, the range check two lines further down). Related: `flag-test-and-order-keeps-word-ands.md`.
