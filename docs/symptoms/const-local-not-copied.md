**Symptom:** the original copies a small constant vector or colour from `.rodata` to the stack (`vldr d16` /
`vstr`, or `vld1.64` / `vst1.64`) and passes the stack copy, while ours passes the `.rodata` address directly.

**Try:** drop `const` from the local: `RwV3d axis = {0.0f, 1.0f, 0.0f};`. A `const` local with a constant
initialiser is folded into the constant itself (`CPlayerSkin::RenderFrontendSkinEdit`).
