# __aeabi_memclr4 instead of __aeabi_memclr

Family: 4.4

**Symptom:** a `memset(p, 0, n)` links to `__aeabi_memclr4` (or `memset4`/`memclr8`) where the original calls
`__aeabi_memclr`: same instructions, so `tools/funcdiff.py` reports the function as matching (the call's bytes are a
relocation), but the relinked library differs in the `blx` target.

**Try:** clang picks the aligned helper from the pointer's type (`RwInt32 *` is 4-aligned). Cast the pointer
(`memset((void *)tkGlobals->imageBuffer, 0, size)`) so the alignment is unknown, keeping the member's type from the
DWARF (`RtTileDefaultArchive`, `rttilerd.cpp`). Check a unit's relocations against its piece's
(`llvm-readelf -r build/cc/.../x.o` and `build/split/obj/.../x.o`) when `make` differs only inside a "matching" one.
