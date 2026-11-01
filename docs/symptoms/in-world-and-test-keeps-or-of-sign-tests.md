# Out-of-range test kept as `(X | Y) < 0` plus `> 11` tests

Family: 4.2

**Symptom:** the original tests a 2D block index as `X > 11 || Y > 11` (`cmp`/`it le`/`cmple`/`bgt`) and then
`(X | Y) < 0` (`orr` + `cmp #0` + `blt`), where ours folds each coordinate's pair into an unsigned range check
(`uxth`/`cmp #0xb`/`bhi` twice), whatever the order of the four `||` terms of an out-of-world test. A sixteen-bit
local also gives an `else if (Y == 11)` that the original turns into selects.

**Try:** the in-world test with both sign tests first, `if (X >= 0 && Y >= 0 && X < 12 && Y < 12) { ...edges... }`
(its `&&` sits at the same column as `X > 11 ||`): InstCombine pairs the two sign tests into `(X | Y) >= 0` before it
sees the bounds. `CWaterLevel::RenderWater` (16 bytes) matched so, with `bool bBlockOne = true;` and
`bBlockOne = false;` at the top of the in-world block (its location list: 1, then 0 on the in-world path, then 1).
