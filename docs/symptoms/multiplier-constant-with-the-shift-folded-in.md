# `x * 0x11 << 24` comes out as `orr`, the original's `add`: the shift was in the constant

Family: 4.7

**Symptom:** a nibble widened to a byte and shifted into the top byte: ours `orr.w r1, r1, r1, lsl #4` then
`lsls #24`, the original `add.w r1, r1, r1, lsl #4` then `lsls #24`, everything else equal
(`dxtSwizzler_CreateUncompressedTexture32`'s DXT3 alpha, #10).

**Try:** look for the multiplier in the DWARF (`tools/locals.py`): the local `alphaMult` has
`DW_AT_const_value 0x11000000`, so the source is `(b & 0xF) * alphaMult` with no `<< 24`. A multiply by a
non-power-of-two survives InstCombine and the DAG expands it to `add` and shifts; `(x * 0x11) << 24` lets InstCombine
see `x * 17` on a 4-bit value and turn the `add` into an `or` (no common bits).
