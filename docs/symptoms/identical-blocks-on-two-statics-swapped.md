# Two identical blocks on different file statics in the wrong order

Family: 4.10

**Symptom:** every function of a unit matches with `tools/funcdiff.py`, but once the unit builds from `src/` the
relinked `.text` differs in a few literal-pool words by ±4 (or the size of a static): pc-relative offsets to the
unit's file statics. Two blocks that compile to the same instructions (`if (p) { destroy(p); p = NULL; }` for two
pointers) were written in the other order, so each pool word points at the other static. funcdiff masks the pool's
relocations, so only `make` sees it.

**Try:** swap the blocks. `_rpMatFXPipelinesDestroy` (effectPipesMBR.cpp) destroys the world-sector pipeline before
the atomic one. The line table can't tell the blocks apart; compare the piece's pre-resolved pool words with
`llvm-objdump -dr` on our object to see which static each pool entry names.
