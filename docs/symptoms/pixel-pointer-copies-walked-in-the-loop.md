# Pixel loops: `pXPixels2` copies are walked pointers, not indexed

Family: 4.5

**Symptom:** a loop over 4-byte pixels (`for (i = 0; i < width * height; i++)`) whose original addresses every
pixel as `[base, i, lsl #2]` (one counter, `add rN, base, i, lsl #2` for the other channels), while ours, written
as `pDestPixels[i * 4 + k]`, has LSR create separate pointer IVs and a counter; sizes off by 2 to 8 bytes, and
`-debug-only=loop-reduce` says "The search space is too complex", after which the narrowing deletes the scaled
formulae. The DWARF lists `uint8 *pSrcPixels2`/`pDestPixels2` locals whose location is the base's register for the
whole function (the walked values' `dbg.value`s are dropped when LSR rewrites the pointer phis).

**Try:** `uint8 *pDestPixels2 = pDestPixels;` after the locks, `pDestPixels2[k]` accesses, and `pDestPixels2 += 4;`
for each pointer at the end of the body: LSR then picks the single scaled counter. All three
`CClothesBuilder::BlendTextures` matched (`src/Code/Clothes/ClothesBuilder.cpp`); the 5-argument one's
`destColour.alpha = pDestPixels[3]` is the unwalked base (every pixel gets the first pixel's alpha).
