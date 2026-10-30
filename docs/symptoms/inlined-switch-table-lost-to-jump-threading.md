# An inlined switch is a `tbb` in ours where the original reads a .rodata table

Family: 4.1

**Symptom:** a small function that maps a value through a `switch` (`GetRQFormatForRaster`) is a `.rodata` lookup
table in the original, both out of line and where it's inlined (`_rwOpenGLRasterUnlock`); ours inlines it as a
`tbb` whose cases also compute a later flag, and the out-of-line copy's table lands in its own constant island
(`adr`, 16 bytes longer) because it has only one user.

**Try:** look at how the caller uses the switch's result. `bool makeMips = (f == TF_RGBA_8888 || f == TF_RGB_888) &&
(RwRasterGetFormat(raster) & rwRASTERFORMATAUTOMIPMAP);` let jump threading fold `makeMips` into the switch cases
before SimplifyCFG built the table; with the format test first, `(RwRasterGetFormat(raster) &
rwRASTERFORMATAUTOMIPMAP) && (f == ...)`, the switch stays a table (shared with the out-of-line copy, so it moves to
`.rodata`) and `f == 0 || f == 1` becomes `f < 2` as in the original. The line table's columns had the format test
left of the `&&`.
