# A counter whose location list skips some loops

Family: 4.5

**Symptom:** a function with several similar loops matches in size only with a shape the line table contradicts, or
is a few bytes long with registers allocated differently (a pointer kept in a register instead of its spill slot).
`tools/dwcmp.py --loclists` shows the shared counter (`x`) with ranges in fewer loops than ours (`=0 r2 =0 r6`
against four pairs), and `tools/lines.py --cols` puts the counting loops' increments at different columns: the
`++` of `for (x = 0; x < width; x++)` in some, the bound's own column (`while (` + 1) in the others. A row pointer
the DWARF declares per loop has no location in the loops where ours keeps it in a register.

**Try:** the loops without the counter's ranges don't use it: they count the bound down (`while (width--)`) and walk
their pointers (`*dst++ = v;`, `&palette[*src++]`, `color = src++`); LSR turns both back into one index, so the code
looks the same as an indexed loop but the counter is gone from the DWARF. A pointer walked with `++` also loses its
location after the first iteration, where an indexed one keeps the row register. `_rwPalQuantMatchImage`
(`palquant.cpp`): the unpacked loops as `while (width--)` with pointer walks, the packed ones keeping `x` (for
`x & 1`) but reading `*srcLinePixels++`, `dstLinePixels = dstpixels;` before `width = img->width;` (its location
list starts in `dstpixels`' spill slot), and the line table's `height = img->height; while (height--)` rows: every
location list matches and the function left `config/nonmatching.csv`.
