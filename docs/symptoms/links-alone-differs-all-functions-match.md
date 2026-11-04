# All functions match on arm64 and the unit still doesn't link

Family: 4.10

**Symptom:** `tools/funcdiff.py lib/arm64-v8a/libGTASA.so` shows no `XX` for the unit, yet `tools/arm64link.py` lists
it, because funcdiff ignores the bytes the linker fills in. The section set says which: `.text .symtab .strtab` with a
few bytes off in `.text` is erratum 843419 veneers (`e843419@<bfd id>_<section id>_<offset>`) renamed because a section
number moved, and their hash order with them; an `adrp`/`add` to another address, often the same `add` in several
units, is a string tail-merged into another host; `.dynsym .text .rodata .eh_frame_hdr .eh_frame` is `.rodata` changing
size, which moves everything after it.

**Try:** it's usually not the unit's source. Link it alone and compare bytes (`tools/arm64link.py OBJECT` leaves the
grafted object in `build/arm64/check`), then look at the split's and graft's view of it: a section name the piece
doesn't have with dynamic relocations takes a section number (`.rela.data.rel.ro._ZTV...`); a pool or string that the
piece's neighbour owns, because the section's first entry merged away and its mapping symbol points back
(`_foreign_tails`); a string host in a plain `.rodata` piece. `WidgetButtonDrop.cpp` was the first, `WidgetButtonZoom`
the second, `WidgetButtonVCShoot .cpp` the third (`docs/source-layout.md#the-arm64-build`).
