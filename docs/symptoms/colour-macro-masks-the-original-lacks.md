# Colour macro masks the original lacks

Family: 4.7

**Symptom:** the colour stores of an immediate-mode vertex (`RwIm3DVertexSetRGBA`) have `uxtb` masks after each
`vcvt.u32.f32` in ours and none in the original; ours is a few bytes longer. (The reverse of the row about masks
the original has and ours doesn't.)

**Try:** pass the macro byte values already converted, `RwIm3DVertexSetRGBA(v, (UInt8)(colMult * 200.0f), ...)`:
the macro's own `(RwUInt8)(RwUInt32)(x)` then casts a byte, and the conversion is the direct `fptoui` to `i8` that
clang lowers without the mask (`CHeli::SearchLightCone`).
