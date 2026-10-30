# Halving compare folded with `/ 2`

Family: 4.7

**Symptom:** the original halves a value and compares the halved one (`lsrs r3, r2, #1; cmp r3, #1; mov.w r3, #1;
it hi; lsrhi r3, r2, #1`); ours compares the unhalved value (`cmp r2, #3`) and comes out 4 bytes shorter per clamp.
The source was `x / 2 > 1 ? x / 2 : 1` on an unsigned value: InstCombine turns each `udiv` into its own `lshr`, and
the compare's one-use `lshr` folds into `x > 3`.

**Try:** `(x >> 1) > 1 ? (x >> 1) : 1` (or a `Max(x >> 1, 1u)` helper, when the DWARF lists one): the `lshr`s are
there from the start, EarlyCSE merges them, and the compare keeps the shared halved value.
`TextureListing::GetMipCount` (`batexdb.cpp`).
