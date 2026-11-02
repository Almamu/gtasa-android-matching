# Pointer increments give the original's indexed addressing

Family: 4.5

**Symptom:** a byte-shuffling loop (`dst[3x + k] = src[4x + j]`) walks two pointers in ours (`adds r0, #4`,
`adds r1, #3`, stores at negative offsets) while the original keeps only the counter and indexes from fixed bases
(`add.w r1, src, x, lsl #2`, `add.w r2, x, x, lsl #1`, `strb [dst, r2]`); the registers of the surrounding loop differ
too. The line table puts each store at the `=` of a short statement (column 17 with the load at 19 for a 6-tab
statement: `pixels[0] = garbage[2];`).

**Try:** write the body with constant indexes and pointer increments (`pixels[0] = garbage[2]; pixels[1] = garbage[1];
pixels[2] = garbage[0]; pixels += 3; garbage += 4;`): LSR then rewrites the pointers in terms of the counter. Written
with `x * 3` and `x * 4` indexes, LSR makes them pointer IVs. A second pointer local that is freed later
(`garbageMem` beside `garbage`) is the hint that the source moves a copy. `_rwOpenGLNativeTextureReadD3D8` (d3d8tex).
