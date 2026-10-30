# Two compares both evaluated and selected

Family: 4.2

**Symptom:** the original computes two compares of the same value into flags (`cmp r6, #8; it ne; movne r3, #1`,
`cmp r6, #4; it ne; movne r2, #1`) and picks one with `it eq; moveq r2, r3` on a third test before branching; ours
branches on the third test first and tests one compare in each arm. A ternary between the two compares
(`c ? d != 4 : d != 8`) and `||`/`|` forms of it keep the branches.

**Try:** a constant chosen by an `if`/`else` on the same test, then the condition written against that constant:
`if (format & PAL4) rasterPalSize = 16; else rasterPalSize = 256;` and
`if (((imageDepth != 4) && (rasterPalSize == 16)) || ((imageDepth != 8) && (rasterPalSize == 256)))`
(`OpenGLRasterPalettisedSetFromImage` inlined in `_rwOpenGLRasterSetImage`; the line table's columns, the `!=` of
both lines at column 22 and the `&&` at 28, gave the shape).
