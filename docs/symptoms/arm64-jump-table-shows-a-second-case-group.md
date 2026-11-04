# arm64's jump table with only two targets shows a second case group

Family: 4.1

**Symptom:** a `switch` on arm64 where ours builds bit tests (`lsl x10, x10, x9`, a 64-bit mask, `cbnz`) and the original
a jump table (`ldrsw x9, [x8, x9, lsl #2]; br`), though the table holds only two targets beside the default; armv7
matches either way.

**Try:** split the labels into two groups with the same body. Two identical empty bodies stay apart until after
instruction selection (a phi's value keeps them from folding into the join), so the switch lowering counts three
destinations with five compares, which `isSuitableForBitTests` refuses; the branch folder merges them afterwards.
`CWidgetRegionHydraulics::Update` (406, 443, 486 and 525, 531).
