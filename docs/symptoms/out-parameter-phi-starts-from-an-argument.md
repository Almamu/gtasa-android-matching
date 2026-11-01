# An inlined helper's out value starts from one of its arguments

Family: 4.9

**Symptom:** a helper that writes `*out` only on some loop iterations is inlined, and in the original the loop's phi
for the out value starts with an explicit copy of one of the helper's arguments (`mov r8, r10` / `mov r1, lr`
before the loop, the register holding the `index1` argument). Ours starts it from the variable's previous value, so
the out variable becomes live around the caller's outer loop: an extra stack slot loaded and stored at the loop head,
a larger function (bameshop's `_rpTriStripMeshCreateOutput`: 1936 bytes, idiff 0.24, against 1834).

**Try:** give the helper a default before the loop, `*index = index1;` (here `_rpTriStripPolygonStripIndex`): the
inlined phi then starts from that argument and the out value is dead between calls. In `_rpTriStripMeshCreateOutput`
this alone took the rebuilt draft to the original's size with every instruction aligned. Check the phi's starting
copy in each inlined copy of the helper: all of them start from the same argument.
