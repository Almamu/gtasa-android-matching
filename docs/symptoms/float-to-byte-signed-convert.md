**Symptom:** a float expression stored into a byte (`RwRGBA` field, `UInt8`) converts with `vcvt.s32.f32` in the
original and `vcvt.u32.f32` in ours (or the other way round), same size otherwise.

**Try:** a direct store converts unsigned (`col.red = Colour1 * R1 + Colour2 * R2;` gives `vcvt.u32`); an `(Int32)`
cast first gives `vcvt.s32`. `CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours` has the cast, and the unbuffered
`RenderOneXLUSprite_Rotate_2Colours` doesn't, though their code is otherwise alike.
