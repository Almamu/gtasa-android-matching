# Pixel index reloaded after each byte store

Family: 4.9

**Symptom:** a per-pixel loop that copies palette entries byte by byte reloads the index (`ldrb r6, [r5, r4]`) before
every store in ours; the original loads it once and keeps the entry's address (`add r6, r1, r6, lsl #2`), and the
function is 14 bytes shorter.

**Try:** a pointer local for the entry, as the DWARF's lexical blocks show (`RwRGBA *col = &palette[*imgPixelsCur];`
then `rasPixelsCur[0] = col->red; ...`): byte stores may alias the index array, so `palette[imgPixels[x]].red` is
re-evaluated per store (`OpenGLRasterNormalSetImage` in `baconvgl.cpp`). The two stride updates at the row's end also
swap registers: the original's order was `imgPixels += ...;` then `rasPixels += ...;`.
