**Symptom:** a lookup by a 2-bit field of a byte (`colorTable[(b >> 2) & 3]`) is a different instruction pair in the
original: it masks first and scales the masked value (`and r12, r12, #0xc; lsr.w r12, r12, #1; ldrh [r3, r12]` for
a u16 table, `and #0x30; lsrs #3`), where ours extracts the field (`ubfx`) and shifts it by the element size. The
function comes out shorter.

**Try:** write the index mask-then-shift, `colorTable[(b & 0x0C) >> 2]`, `(b & 0x30) >> 4`, `(b & 0xC0) >> 6`.
`OrBlockToPixels<T>`/`AssignBlockToPixels<T>` (DXTTextureSwizzler.cpp, both instances) matched so. The 3-bit DXT5
alpha indices in `dxtSwizzler_CreateUncompressedTexture32` are written the same way (`(b & 0x38) >> 3`).
