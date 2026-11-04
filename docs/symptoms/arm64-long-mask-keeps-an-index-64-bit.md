# A long mask keeps an index in 64 bits on arm64

Family: 4.7

**Symptom:** arm64 shows `and x9, x9, #mask` and `lsr x9, x9, #10` then `ldr w8, [x8, x9]` where ours has
`ubfx w9` and a scaled `ldr`; armv7 matches either way. A `1 <<` shows `lsl x` in the original and `lsl w` in ours.

**Try:** an `unsigned long` constant, 32 bits on armv7 and 64 on arm64: `_rwSqrt`'s `(result.nUInt & 0xFFF000UL) >> 12`,
`PalettizeImage`'s `1UL << depth`. The columns of `_rwSqrt`'s line leave 20 characters for the shift, so the original
probably spells these with macros (**unconfirmed**).
