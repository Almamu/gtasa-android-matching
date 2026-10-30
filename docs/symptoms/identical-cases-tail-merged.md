# Two case labels share code at line 0 and keep their branches

Family: 4.1

**Symptom:** two models reach one block of the original (two `beq` to it), the block's line is 0, and its select
(`bFireGun ? 1 : m_SelectedWeapon`) stays a branch (`cbz` then a shared store) where ours, with the labels grouped
over one body, if-converts it (`ite eq; ldrbeq; movne`).

**Try:** separate cases with identical bodies: the line 0 is BranchFolder's tail merge of the two copies, and each
copy's diamond is laid out before the merge. SelectPlaneWeapon in `Vehicles/Vehicle.cpp` (425/576 and 447/464).
