# arm64: a compare's operands swapped because the counter is a trunc

Family: 4.5

**Symptom:** arm64 only, same size: a loop's `cmp w8, w24; b.lo` comes out `cmp w24, w8; b.hi` (`length < avail`
with `length = strlen(...)` truncated to 32 bits). InstCombine's first run, before loop rotation, puts the `sub`
(complexity 5) before the `trunc` (4). The DWARF shows the counter as `=0` after the path that leaves the loop.

**Try:** end the loop the way the location list says: `length = strlen(string); while (length) { ... }` with
`length = 0;` on the leaving path instead of `break`, and the next `strlen` at the end of the other path. The
header's phi then has a constant incoming value, so InstCombine can't fold it into a `trunc` of a phi, and the compare
keeps its order. In the original, the loop's `strlen` has the line before the loop test (both copies, merged).
`RtCharsetPrintBuffered` (`chrprint.cpp`, #1753).
