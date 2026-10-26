**Symptom:** every function of a unit matches, but `.rodata` grows by a constant table's size (16 bytes for a
`const u32 lut[4]`), and the unit's piece has no `.rodata` of its own: the original's table went into a mergeable
`.rodata.cst16` and ld merged it with an identical table of another unit.

**Try:** compare the `.rodata.cstN` alignment of our object with the other unit's piece (`llvm-readelf -S`): ld
only merges sections with the same entry size and alignment. Ours was 4-aligned where the other copy is 8-aligned
(`RQES2ATCConversion.cpp`'s `lut` against `DXTTextureSwizzler.cpp`'s). `__attribute__((aligned(8)))` fixes the
alignment but makes clang name the table (a local symbol the original doesn't have), so the unit is in `wip/`.
Where the original's 8 came from is unconfirmed (ARM's CodeGenPrepare raises a `memcpy` source's alignment to 8).
