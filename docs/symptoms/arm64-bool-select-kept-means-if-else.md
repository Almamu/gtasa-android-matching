# arm64 keeps a `csel` where a bool's ternary folds to a shift: the original was an `if`/`else`

Family: 4.8

**Symptom:** armv7 matches, but arm64 has `cmp w8, #0; mov w8, #2; csel w1, wzr, w8, eq` (or `mov w8, #4; csel w0,
wzr, w8, eq`) where ours has `lsl w1, w8, #1` (or `cset; lsl #2`): a value that is a power of two or 0 depending on a
bool. The line table puts the compare at an `if` condition's column.

**Try:** write the ternary (`x = b ? K : 0`, `return p ? A : B`) as an `if`/`else` with an assignment or a `return` in
each arm. The ternary's `select` of the bool is folded into a shift by InstCombine; the `if`/`else` becomes a select
too late for that fold. `PadHandler`'s inlined `HandlePadDown` (event.cpp), `CdStreamThread`'s error
(eecdstream_osw.cpp), `AndroidFile::AsyncState` (ANDFile.cpp), `AND_OnSnapshotSelected` (ANDGameService.cpp), #1944.
