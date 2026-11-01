# Nested search loops: the last test compares against the previous loop's bound

Family: 4.5

**Symptom:** a function inlining a four-way search (`for i` over poly1, then `for j`/`for k`/`for l` searching
poly2..poly4 for the same vertex, each followed by `if (x < polyN->numEdges)`) is 6 bytes short and allocates the
bounds differently; in the original the last test, `cmp r4, r10` on line 2198, compares `l` with the register that
holds poly3's `numEdges` (loaded for the `k` loop), not poly4's.

**Try:** write the original's bug: `if (l < poly3->numEdges)`. `_rpTriStripPolygonSharedVertex4` in
`RpTriStripDefaultCost` (bameshop.cpp) matches with it. Check each loop bound's register against the load that
produced it before assuming the source is right.
