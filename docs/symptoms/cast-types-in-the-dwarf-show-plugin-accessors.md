# Cast types in the DWARF show how plugin data was accessed

Family: 4.11

**Symptom:** a unit reads and writes an RW plugin's data at offsets that a struct can't give on arm64
(`VisibilityPlugins.cpp`: the clump's alpha at plugin+4, inside the 8-byte callback pointer, with 16 bytes
registered), and the DWARF has no struct for the plugin.

**Try:** list the compile unit's pointer types (`llvm-dwarfdump --debug-info`, the CU's `DW_TAG_pointer_type`s):
clang keeps the destination type of every explicit cast (`EmitExplicitCastType`), so the types the accessor macros
cast to show up even when no variable has them. `VisibilityPlugins.cpp` lists `int16 *`, `uint16 *`, `u_native *`,
`ClumpVisibilityCallback *`, `int32 *` in a row and no plugin struct: the accessors are
`*RWPLUGINOFFSET(int16, atom, offset)`, `RWPLUGINOFFSET(uint16, atom, offset)[1]` (the `[1]`, not
`offset + sizeof(int16)`, gives arm64's `add x, base, off; ldrh [x, #2]`), ... `RWPLUGINOFFSET(int32, clump,
offset)[1]` for the alpha, and the registered sizes are `plugInSize` (a local the DWARF gives as 4 and 8, so
`sizeof(void *)`) and `plugInSize * 2`. A struct of ours that the original doesn't have also shows as an extra type
in our object's DWARF.
