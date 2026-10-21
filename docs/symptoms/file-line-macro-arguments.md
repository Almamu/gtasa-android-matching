**Symptom:** a call to an error helper (`BitfieldError`) differs only in an immediate line number (`movw r2, #0x462`),
and the unit's `.rodata` string for the file name differs (`../Core/FileLoader.cpp`); or a string promoted into the
literal pool is a few bytes longer than the original's, which shifts every later pool offset.

**Try:** the original passes `__FILE__` and `__LINE__` (and a stringized expression). Put
`#line N "../Core/FileLoader.cpp"` (the original's path as the DWARF's line table names it) right before the
statements, and write the stringized expression with the original's spacing (`GetEndianBitfield(val,0x1,0)`: `#x`
keeps whether tokens were separated) between `// clang-format off` and `// clang-format on`
(`CFileLoader::LoadCollisionModelVer2`/`Ver3`). The check itself compared the new value with the bitfield's current
contents before assigning it (`cmp r4, r4` when the compiler could see they're equal); an assign-then-compare macro
folds away.
