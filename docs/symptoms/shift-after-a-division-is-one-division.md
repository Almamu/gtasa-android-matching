# A division and a shift that the original does as one division

Family: 4.7

**Symptom:** the original divides a small unsigned value by an odd constant with a pre-shift and a multiply-high
and nothing after (`lsrs r2, r2, #4; umull r2, r5, r2, r11` with r11 = 0x24924925, the result used as is: a
division by 112), where ours does the full `/ 7` (`umull`, `sub`, `add ... lsr #1`) and shifts after (`lsr #6`):
about 10 bytes more per value, and the extra registers change the allocation of the whole function.

**Try:** one division by the product, `(6 * a0 + 1 * a1) / (7 * 16)` (or `/ 112`), not `(...) / 7 >> 4`. LLVM
r300080's InstCombine has no fold for `lshr (udiv X, C1), C2`, and `BuildUDIV` only drops the add fixup when the
divisor is even (it pre-shifts the dividend then); `/ 7 / 16` does fold into one `udiv` but puts its instructions
at the second `/` in the line table, a single division puts them at the first `/`'s column, as in the original.
`dxtSwizzler_CreateUncompressedTexture16`'s 4-bit DXT5 alphas (`DXTTextureSwizzler.cpp`, lines 572-582: column 62
is the `/` of `/ 7`).
