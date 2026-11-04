# A unit doesn't link on arm64 because of what its neighbours' mapping symbols say

Family: 4.10

**Symptom:** every function matches, and the unit adds or loses a few `.rodata` bytes, or differs in veneers or one
`.symtab` byte. Listing the strings and pool entries only the compiled object has, and only the piece has (compare
their mergeable sections), names the entries involved.

**Try:** read `.rodata`'s mapping symbols (`$d.N`) around them, with their objects. Each object's first entry of each
mergeable section has one, and when that entry was merged into an earlier object's section the symbol points there.
So a symbol of another object inside a section marks a mergeable entry, however short or odd it looks (`"wb"` after
`bastream.o`'s jump tables, `DXTTextureSwizzler`'s 32-byte table). When it lands just after the object before's own
section it's in link order and reads as the object's start, and everything after it changes hands (`pngread.o` took
`pngpread.o`'s strings). A symbol at the end of a run of zeros can be alignment: `printf("...\n")` becomes `puts`, whose
string, over 16 bytes, goes to `.rodata.str1.16` (`Directory.cpp`), and the padding looks like the object before's
data (`Crime.o`). An object with no piece section of a class must get one for such a symbol, not an empty `.rodata`:
that miscounts sections and its position follows its neighbours. Fixed in `tools/split64.py`: `_foreign_marks`,
`_marked_pool`, `_foreign_heads`, `_aligned_strings`, `merged_entry`.
