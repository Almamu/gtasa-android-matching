**Symptom:** a float turned into a table index is converted with `vcvt.u32.f32` and then masked with `uxtb` in the
original; ours has the same `vcvt.u32.f32` but no `uxtb` (and the function is a few bytes shorter).

**Try:** convert to a 32-bit unsigned first, then to the byte: `ms_SinTable[(UInt8)(UInt32)(Arg * 256.0f / TWOPI)]`
(`CMaths::SinTabel`/`CosTabel`, seen in `CSprite2d::DrawCircleAtNearClip`). A direct `(UInt8)(float)` is an
`fptoui` to `i8`, which clang lowers without the mask.
