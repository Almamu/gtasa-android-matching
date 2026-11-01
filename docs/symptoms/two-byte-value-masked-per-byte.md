# A 16-bit value built from two bytes stays materialised when one mask spans both bytes

Family: 4.7

**Symptom:** ours builds `hi << 8 | lo` once (one `orr`) and masks it (`and r5, r11, #0x7e0`), and a later compare
reuses it; the original never builds it: every channel masks the high and low byte separately (`(hi << 8) & 0x700`,
`(lo >> 3) & 0x1c`), and the compare recomputes `hi << 8 | lo` in its own block. In
`dxtSwizzler_DecodeDXTColorBlock8888` (#10, inlined `From16To32(u2)` called with `dxtBlock[1] * 256 + dxtBlock[0]`)
the red (`& 0xF800`) and blue (`& 0x001F`) channels already split, by InstCombine's multi-use demanded-bits rule (a
mask that only covers one byte returns that byte's operand), but green's `& 0x07E0` covers both bytes, so the `or`
stays, GVN shares it with the compare, and register pressure spills a parameter: 420 bytes against 466.

**Try:** read the channel's line by its columns: here line 259's five columns (19, 35, 58, 64, 100) fit exactly
`((((src & 0x0700) >> 3) | ((src & 0x00E0) >> 3) | ((src & 0x0700) >> 9)) << 8)`, a mask per byte. With it every
channel splits, the combined value dies, and the decoder came out at the original's size (and matched after one more
operand-order fix); `CreateUncompressedTexture32`, which inlines it twice, went from 1362 to 1900 bytes.
