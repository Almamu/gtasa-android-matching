# Two case labels share code at line 0 and keep their branches

Family: 4.1

**Symptom:** two models reach one block of the original (two `beq` to it), the block's line is 0, and its select
(`bFireGun ? 1 : m_SelectedWeapon`) stays a branch (`cbz` then a shared store) where ours, with the labels grouped
over one body, if-converts it (`ite eq; ldrbeq; movne`).

**Try:** separate cases with identical bodies: the line 0 is BranchFolder's tail merge of the two copies, and each
copy's diamond is laid out before the merge. SelectPlaneWeapon in `Vehicles/Vehicle.cpp` (425/576 and 447/464).

Also `CRealTimeShadow::Update` (#252): its first statement is `switch(m_rpObjectType)` (the load is at column 12,
`switch(`'s parenthesis plus one, and both compares at the statement's column 5) with the same four-line body in
`case rpCLUMP:` and `case rpATOMIC:`; the merged copy's `RwV3dTransformPoints` call is at line 0. One shared body (or `||`) becomes a range check (`subs; cmp #1; bhi`). And
`_rwD3D8FindCorrectRasterFormat` (#510): the `orr #0x600` shared by its 888 and LUM8 cases is at line 0, so the
bodies were two copies, which must still differ when the first SimplifyCFG runs (or it folds the cases into one
masked compare): `format |= rwRASTERFORMAT888;` and `format &= ~rwRASTERFORMATLUM8; format |= rwRASTERFORMAT888;`,
which InstCombine only makes the same later.
