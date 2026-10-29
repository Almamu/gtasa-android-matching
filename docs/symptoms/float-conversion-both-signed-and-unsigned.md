# One value converted to float both signed and unsigned

Family: 4.6

**Symptom:** the original converts the same narrow value (a `uint8` from `uxtb`) to float twice, once with
`vcvt.f32.s32` and once with `vcvt.f32.u32`, and the uses of the unsigned one share their products; ours converts it
once (signed) and shares that everywhere, a few instructions shorter.

**Try:** route the unsigned uses through memory: store the value and read it back as the argument
(`m_BelowHorizonGrey.green = bhg; ... = InterpValInt(m_BelowHorizonGrey.green, ...)`). InstCombine turns
`sitofp(zext(load))` into `uitofp`, and GVN only forwards the stored value afterwards; the use EarlyCSE forwards
first becomes `sitofp(and x, 255)`. The seeding stores are dead and leave nothing (`CTimeCycle::CalcColoursForPoint`).
