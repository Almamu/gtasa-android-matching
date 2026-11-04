# arm64: bit tests where the original has a jump table

Family: 4.1

**Symptom:** armv7 matches (a `tbb`/`tbh` table on both sides), but on arm64 ours lowers a case range to bit tests
(`lsl x10, x10, x9; and x10, x10, #mask; cbnz`) where the original has an `ldrsw`/`br` jump table for the same range,
and the function differs in size. The original's table entries go to only two distinct blocks.

**Try:** count the destinations the switch had *at instruction selection*, not in the final code. LLVM 5's
`buildJumpTable` gives up on a cluster that `isSuitableForBitTests` accepts: at most three destinations, a range that
fits in a register (32 bits on armv7, 64 on AArch64) and enough compares (one destination and 3 or more, two and 5 or
more, three and 6 or more). A 46-wide range with five cases going to two blocks is a bit test on arm64 only; armv7
can't, so both builds of the same source differ. The original must have had a third (or fourth) destination there,
blocks that branch folding merged later (same code, so the table shows two targets). `CWidgetRegionHydraulics::Update`
(models 486..531, two destinations in ours, a table in the original) is still open: its two `bool`s are
`DW_AT_const_value 0` in the original, so the case blocks that set them aren't the source's shape either.
