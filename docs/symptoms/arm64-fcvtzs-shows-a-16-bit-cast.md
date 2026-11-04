# A signed float conversion on arm64 where armv7 has an unsigned one: a 16-bit cast

Family: 4.6

**Symptom:** a float converted to an unsigned value comes out as `vcvt.u32.f32` on armv7 (ours matches) but as
`fcvtzs w1, s0` on arm64, where ours has `fcvtzu`, with no masking after it. No 32- or 64-bit type gives both: `long`,
`unsigned long` and `u_native` all change armv7 or give an `x` register.

**Try:** a cast to a 16-bit unsigned type, `(UInt16)(...)`. Type legalisation promotes an `i16` `fptoui` to an `i32`
conversion and asserts the zero extension; AArch64 has no legal `i32` `fptoui` at that point and takes `fptosi`, ARM
keeps `vcvt.u32`. The columns showed the cast: `(UInt16)(` at 15, the `*` at 39 (`fScalingFactor *
(float)m_originalFrequency`). `CAEStreamingChannel::SetFrequencyScalingFactor`.

The 8-bit case: a float passed to `RwIm3DVertexSetRGBA` (whose `(RwUInt8)(RwUInt32)(a)` converts unsigned on both
builds) came out `fcvtzs` on arm64 and `vcvt.u32.f32` on armv7 in the original. `(RwUInt8)traceAlpha` at the call
gives both: `CBulletTraces::Render` (specialfx.cpp).
