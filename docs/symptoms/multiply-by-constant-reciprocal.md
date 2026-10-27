# A `vmul` by a constant where the source divides

**Symptom:** the original multiplies by a constant that is the reciprocal of a round number (`0x3d088889`, 1/30,
loaded into a register or a constant vector), where ours has a `vdiv` by 30. Without fast-math clang never turns a
division by a constant into a multiplication, so the shape is in the source.

**Try:** write the reciprocal: `nLoopStart * (1.0f / 30.0f)`, not `nLoopStart / 30.0f`. That made
`CWeaponInfo::LoadWeaponData` match (`wip/Code/Core/Init_overlay.cpp`); four of its conversions then vectorise into
one `vmul.f32 q8, q8, q4`.
