# Loads in one order and `mul` operands in the other: a sign-extended operand

Family: 4.7

**Symptom:** arm64 `ldrsw x9, [a]; ldrsw x10, [b]; mul x0, x10, x9` where ours has the two `ldrsw` swapped, or swapped
`mul` operands. Writing the operands the other way round moves the difference to the other side. armv7 matches.

**Try:** Reassociate swaps a multiply of two loads, so `a * b` becomes `mul b, a` with `a` loaded first. Ours sign-extends
the result (CodeGenPrepare then moves the extension onto the operands, in the swapped order); `(size_t)a * b` extends
them in source order first (`_rwOpenGLRasterLock`'s `RwDriverMalloc((size_t)rasterParent->stride * rasterParent->height)`).
Where the `mul` itself is the wrong way round, try the other source order: `memcpy(..., image->height * image->width)` in
`OpenGLRasterPalettisedSetFromImage`. The cast's spelling is **unconfirmed**; a `size_t` macro would do the same.
