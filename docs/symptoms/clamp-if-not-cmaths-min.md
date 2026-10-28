# Clamp compiled as compare and select, not vmin

Family: 4.6

**Symptom:** the original clamps a float to an upper bound with `vcmpe`, `vmrs` and an `it gt; vmovgt` select, where
ours (written `x = CMaths::Min(x, bound)`) has a single `vmin.f32`. Often also guarded by a flag (`it eq; vmoveq`
after the select). The function is a few instructions longer in the original.

**Try:** write the clamp as an `if` that assigns the bound: `if (!m_useSprint && ratio > 2.0f) ratio = 2.0f;`
(`CTaskComplexTrackEntity::CalcMoveRatio`, and its inlined copy in `CTaskComplexTrackEntity::ControlSubTask`).
