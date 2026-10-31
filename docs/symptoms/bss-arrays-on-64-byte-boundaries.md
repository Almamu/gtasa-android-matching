# Arrays in .bss on 64-byte boundaries

Family: 4.10

**Symptom:** every function of a unit matches, but `make` differs in `.bss` (the original's is bigger), `.text`
literals pointing at later statics, `.dynsym` and `.symtab`. In the original piece's `.bss` (`llvm-nm -n -S
build/split/obj/.../X.o`) some arrays start on 64-byte boundaries with unnamed gaps before them (Renderer.cpp:
`ms_aVisibleEntityPtrs` at 0x40, `ms_aVisibleLodPtrs` at 0x1000 after a 0x20 gap, `ms_aVisibleSuperLodPtrs` at
0x1fc0, `ms_aInVisibleEntityPtrs` at 0x20c0); ours packs them 4-aligned. Other units' large arrays (Fire.cpp's
1 KB `m_aFireStatus` at 0x964) aren't aligned, so it isn't a compiler rule for big arrays.

**Try:** `__attribute__((aligned(64)))` on those definitions (cache-line alignment in the source, most likely; the
DWARF of this clang has no `DW_AT_alignment` to confirm it, **unconfirmed**). `CRenderer`'s four visible/invisible
entity pointer arrays: `make` identical with it.
