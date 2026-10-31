# Search result reloaded at one return is a goto out of the loops

Family: 4.5

**Symptom:** an inlined search helper (nested loops that look for a matching element and return it) leaves the
caller with one load of the result after a phi of addresses: every exit, found or not, jumps to the same
`add rX, base, i, lsl #1` and a shared `ldrh`/store, and the found path loads the element again although the
compare had just loaded it. Ours, with `return polygon1->vertIndex[i];` inside the loops, reuses the compare's load
on the found path, so the results reach the caller as a phi of loaded values, the stores aren't merged and the
caller's blocks and registers come out different (`_rpTriStripGetStrip`: 532 bytes against 536, idiff ratio 0.21).
The helper's line table has rows only for its loops, its ifs and the final return line.

**Try:** one exit: `goto found;` from the inner loop to a `found:` label before the single `return ...[i];` (or
`break` for a single loop). Breaking out of the inner loop and testing `if (j < n) break;` in the outer one doesn't
match. `bameshop.cpp`'s `_rpTriStripPolygonSharedVertex2/3` and `_rpTriStripPolygonOtherSharedVertex2` (goto) and
`_rpTriStripPolygonOtherVertex` (break) made `_rpTriStripGetStrip` match.
