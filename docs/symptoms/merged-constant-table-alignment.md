**Symptom:** every function of a unit matches, but `.rodata` grows by a constant's size (16 bytes for a
`u32 lut[4]` or a `float[4]` initializer), or a 16-byte constant's address differs, and the unit's piece has no
such constant of its own: the original's constant went into a mergeable `.rodata.cst16` and ld merged it with an
identical constant of an earlier object.

**Try:** check that the other object's piece writes its pool as `.rodata.cst16` with the alignment clang gives
the constant (`llvm-readelf -S`; 4 for an integer table, 8 for a float constant copied with `vld1`): ld merges only
within a class of equal alignment. `tools/split.py` handles the known cases (`docs/source-layout.md`, "Constant
pools"); `RQES2ATCConversion.cpp` and `EmuRenderTarget.cpp` build from source since 2026-10-30. Also make the local
array non-`const` when the DWARF says so: a `const` local table gets a named `_ZZ...` symbol the original doesn't
have, a plain one an unnamed `.L` constant that ld drops.
