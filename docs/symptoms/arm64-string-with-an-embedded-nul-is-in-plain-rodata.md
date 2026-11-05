# arm64: a string between plain `.rodata` data has an embedded NUL

Family: 4.10

**Symptom:** every function matches and the unit doesn't link: `.rodata` has a string in the middle of the unit's plain
data (after a jump table, before a constant local array), followed by two NULs, where ours has it with the unit's
other strings; the `add`s of that string, the array and the strings after it are off. The string has no symbol, and
armv7 has it in a literal pool (`ARM`'s constant promotion), which tells nothing. `specialfx.o`'s `"finishFlag"`.

**Try:** a literal is only `.rodata.str1.1` if its one NUL is the last byte; with another one inside, LLVM puts it in
plain `.rodata`, in the module's order. `RwTextureRead("finishFlag\0", NULL)` gives those 12 bytes. A local
`char name[12]` is the other way to get them (`"DEFAULT"` in `VehicleModelInfo.cpp`, `"null"` in
`FileLoader_overlay.cpp`), but that one has a local in the DWARF and, unless the call is `readonly`, a copy on the stack.
