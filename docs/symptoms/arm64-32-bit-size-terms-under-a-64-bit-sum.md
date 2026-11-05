# arm64: 32-bit size terms under a 64-bit sum

Family: 4.7

**Symptom:** a size sum stored in a 32-bit variable comes out on arm64 with some terms computed in 32 bits (`add w8,
w0, #8` then a 64-bit `and x8, x8, #0xfffffff8`, a `lsl w9, w27, #4`) and the others in 64 bits (`and x25, x10,
#0x7fffffff8`, `madd x...`), the constant part added last; ours folds the constant into the first term (`add w8, w0,
#0x80`), keeps a 64-bit `lsl x28, x27, #4` shared with a later pointer step, and runs out of a register (an argument
is spilled instead of kept in x19).

**Try:** the 32-bit terms went through a `(RwUInt32)` cast before rounding (`(((RwUInt32)(x) + MASK) & ~MASK)` with a
pointer-sized MASK), the 64-bit ones didn't, and the sum was two statements (`size = (a + b + c); size += (d + e);`),
which the line table's columns show (`p2define`'s `_NodeClone`: 497:53, 498:13/53, 499:13 for the first, 501:10/14/63
and 502:14 for the second; one row per macro). The truncation only narrows a term whose multiply has one use when
InstCombine first sees it, so a pointer step that repeats the term (`block += destnumcli * sizeof(RxClusterRef)`) must
not be an identical expression for EarlyCSE: there it read `result->io.numClustersOfInterest`, just stored, and GVN
forwarded it later, which recomputes the original's `x27, lsl #4` at the step.
