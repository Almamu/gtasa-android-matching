# arm64's 32-bit loop compare beside a 64-bit index shows a pointer walk

Family: 4.5

**Symptom:** arm64 only: the inner loop's address register counts up in 64 bits (`add x15, x15, #1`, `ldrb w,
[x13, x15]`) but the exit test is 32-bit (`cmp w15, w8`, or a 32-bit down-counter `sub w15; cbnz w15`) and the bound
isn't sign-extended; ours compares in 64 bits (`ldrsw`/`sxtw` on the bound, `cmp x15, x8`). armv7 matches either way.

**Try:** the original walks a pointer (`*p++`, or `p->field; p++`) and the `int` counter only counts; indexing with
the counter (`p[x]`) makes IndVars widen it. The DWARF often lists the pointer as a block local (`cpInCur`,
`rpInCur`, `currPixel`, `[no location]`). imrascnv.cpp's `_rwImageFindAlphaType`, the five
`_rwMipmapRasterSetFromImage*` (`*outCur++ =`), `_rwImageSetFromRaster8888`/`888`, and baconvgl.cpp's
`OpenGLImageFindFormat` matched this way. Not `_rwImageFindNearestPaletteColor`: walking `palette` there changed
armv7's registers and still left arm64's 64-bit counter.
