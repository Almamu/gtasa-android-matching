# A backward byte copy: the columns show the pointer form

Family: 4.11

**Symptom:** a backwards copy loop (moving data up after a realloc) matches but for its setup: the original
recomputes the source end with an `mla` (`base + n * size`, then `subs r1, #1`) where ours reuses the product it
subtracted for the length.

**Try:** read the setup lines' columns: each `+`, `*` and `-` is one row. In `RpGeometryAddMorphTargets`
(`bageomet.cpp`) line 668 has `+` at 38, `*` at 48, `numMorphTargets` at 60 and `-` at 77, which is
`src = (RwUInt8 *)morphTarget + (mtsize * geometry->numMorphTargets) - 1;` at depth 2, and the loop body's columns
(`=` 20, `*` 22, `--` 26) are `*dst-- = *src--;` (pointers at the last byte), not `*--dst = *--src;` from the end.
The locals' block (`+0x50..+0x8e`) also put `src`/`dst`/`len` at the top of the `if` body, not in a nested block.
