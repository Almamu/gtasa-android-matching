**Symptom:** after opening a stream, the original sets the result to 0 in two separate blocks (`movs r5, #0` for "open
failed" and again for "chunk not found", the second falling into the one `RwStreamClose` call), and is 4 bytes longer
than ours, which zeroes the result once before the branches.

**Try:** give each failure its own cleanup and `return NULL` (`if (!RwStreamFindChunk(...)) { RwStreamClose(stream,
NULL); return NULL; }`); the backend tail-merges the two close calls into one, with a zeroing block per path
(`RpMTEffectFind`). Assigning `effect = NULL` before a single `if`, or in an `else`, doesn't.
