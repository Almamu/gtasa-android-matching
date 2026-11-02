# A `= 0` initialiser that only changes mem2reg's order leaves a constant location

Family: 4.9

**Symptom:** a loop's two induction registers are swapped (`tools/idiff.py` shows `i` and an offset trading r4/r6)
and the IR before codegen shows the loop header's phis in another order. `tools/m2rorder.py --search` lists, among
others, "flip" for a local that takes mem2reg's quick path because it has a single store (a size computed once at the
end), and "add 1 other" for an alloca the DWARF doesn't have.

**Try:** an initialiser on the quick-path local (`RwUInt32 unlockEndBlockSize = 0;`) gives the original's code, but
check `tools/dwcmp.py --loclists`: when instructions run between the declaration and the first real assignment, the
constant shows up as a `=0` range (or as `DW_AT_const_value` for a local whose other `dbg.value`s are dropped) that
the original lacks. That's a FAKEMATCH, not the original's shape; the null initialiser in
`RpBuildMeshGenerateTrivialTriStrip` (§4.9) leaves no trace only because its `dbg.value` never resolves.
`RxLockedPipeUnlock` (p2define, #1298): any of `unlockEndBlockSize`, `topSortBlockSize` or `numUniqueClusters`
initialised to 0 matches, each with that one trace.
