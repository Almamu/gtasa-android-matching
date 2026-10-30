# A 12-byte vector copy as three `ldr`/`str` pairs

Family: 4.9

**Symptom:** The original copies an `RwV3d` with three word loads and stores straight into the destination's stack
slots; ours (`m.pos = iFrame->t`) uses `vldr d16` plus a word, through an address register.

**Try:** Copy it field by field. In RenderWare it often comes from a macro: when a lexical block's locals (here
`iFrame` and the quaternion macro's `x`, `y`, `z`, `w`, `square`, ...) all have the same declaration line and the code
is one line-table row, the block is a macro's body. `rphanim.cpp`'s `RpHAnimKeyFrameApplyMacro(&m, interpFrame)`
(cast, `RtQuatUnitConvertToMatrix`, then `pos.x`/`.y`/`.z`) matched both loops of `RpHAnimHierarchyUpdateMatrices`.
