# A clamp written in one statement, from the inlined calls' lines

Family: 4.6

**Symptom:** arm64 loads the two clamp constants in the other order (`adrp`/`ldr` of `45.0` and `-90.0` swap registers)
around an `fminnm`/`fmaxnm` clamp; ours computes the value, then clamps it in a statement of its own.

**Try:** the DWARF puts the inlined `CMaths::Min`/`Max` on the expression's own line, so the clamp wraps the
expression: `CTaskSimpleJetPack::RenderJetPack` line 4141 `fXRot = CMaths::Max(-90.0f, CMaths::Min(90.0f,
RADTODEG(m_fThrustAngle) + fHeadingRotate));` (the macro's column 52 and the `+`'s 77 fit it exactly) and 4142
`fYRot = CMaths::Max(0.0f, 45.0f * m_fThrustStrafe);`.
