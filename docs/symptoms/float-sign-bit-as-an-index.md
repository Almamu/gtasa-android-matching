# A float's sign bit as an array index

Family: 4.7

**Symptom:** the original picks one of two array elements by a float's sign with integer code on the float's bits
(`ldr r0, [normal]; lsrs r0, r0, #0x1f; add.w r0, r0, r0, lsl #1; ldr.w r0, [base, r0, lsl #2]`); ours, written
`a[f < 0.0f]`, compares with `vcmpe.f32 #0` and selects 0 or 1, and comes out longer.

**Try:** index with the sign bit read from the float's bits: `bbExtents[*(uint32 *)&normal.x >> 31].x`
(`CEntity::GetIsBoundingBoxOnScreen`, three times, for the box corner nearest each frustum plane). `< 0.0f` can't
become the sign bit (it differs for -0.0f), so the original must have read the bits.
