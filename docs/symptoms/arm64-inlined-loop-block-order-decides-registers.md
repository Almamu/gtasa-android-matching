# An inlined loop's block order decides two callee-saved registers

Family: 4.9

**Symptom:** arm64: a function differs in two or three registers only (`x9`/`x20`, `x25`/`x19` in `batexdb.cpp`'s
`LoadDataFile`), the location lists agree, and no instruction order or phi order of the IR changes it.

**Why:** the greedy allocator's queue and eviction order follow live-interval sizes, which count slot indexes in IR
block order: moving a block of an inlined loop (RLEDecompress's) by a few positions changes which interval holds x19
when the container's address is assigned (x25 is free then, ours takes it).

**Try:** a block-move search over the -O2 IR compiled with `-Xclang -disable-llvm-passes` (rename `%N` values and
labels first so blocks can move): six single moves inside the inlined loop give `LoadDataFile`'s bytes. The source
shape that orders the inlined blocks that way is still open.
