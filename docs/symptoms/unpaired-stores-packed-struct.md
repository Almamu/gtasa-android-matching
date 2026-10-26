**Symptom:** copying a struct into an array, ours pairs two word stores into one `strd` (`strd r3, r6, [r0, #4]`) where
the original stores each word on its own, and the array's growth calls `__aeabi_memmove4` in ours but
`__aeabi_memmove` in the original. The layout is the same and the DWARF doesn't say the struct is packed.

**Try:** declare the struct under `#pragma pack(push, 1)`. Its members are naturally aligned, so the layout doesn't
change, but the accesses become byte-aligned: clang then calls the unaligned `memmove` and doesn't pair the stores.
`TextureCategory` (`TextureDatabase::LoadEntry`, `LoadEntries`, both adding to `categories`); the other texture
database structs in `batexdb.h` were packed too.
