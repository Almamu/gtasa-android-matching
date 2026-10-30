# A redundant mask decides a vectorized term's width

Family: 4.5

**Symptom:** the original's vectorized loop computes some terms at 8 or 16 bits (`vshl.i8`, `vmovl.u8` then
`vshr.u16`, `vmovn.i16`), where ours widens them to 32 bits (`vmovl.u16`, `vshr.u32`, `vmovn.i32`). The scalar code
matches either way.

**Try:** each term's own mask, even a redundant one. The loop vectorizer narrows a chain to the bits its
demanded-bits analysis needs, and InstCombine drops a redundant mask only when the masked value has one use. In
`RQTexture::ConvertToRaw32`, red is `(s & 0xf8) | ((s & 0xe0) >> 5)`. With `0xf8` in both terms, they share one
`and` with two uses, and the channel goes to 32 bits. The line table's columns (the positions of `&`, `<<`, `>>`
and `|`) gave each term's shape, e.g. `((srcData[0] & 0x07) << 5) | ((srcData[1] & 0xe0) >> 3) |
((srcData[0] & 0x07) >> 1)`. Masks that keep the same bits (`0xe0`/`0xff` before `>> 5`) give the same code, so
try them in parallel.
