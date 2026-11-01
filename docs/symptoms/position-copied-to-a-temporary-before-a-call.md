# Position copied to a temporary before a call

Family: 4.9

**Symptom:** before a call that takes a `const CVector &`, the original copies an entity's position into a stack
slot (`vldr d16` / `ldr` then `vstr`/`str` to `sp`) and passes that, with a frame a few bytes bigger; ours passes the
address of the matrix's or the placement's position directly.

**Try:** pass a copy, `CVector(GetPosition())`, when the DWARF has no local for it (`CWorld::FindObjectsInRange` in
`CPlayerPed::KeepAreaAroundPlayerClear`).

The same holds for a global array element and for a by-value `CVector` parameter (`occlusion.cpp`): the original
copies `gOccluderCoors[C]` to `sp+0x20` before each `TheCamera.m_viewMatrix * In` of the inlined `CalcScreenCoors`
(`COccluder::ProcessOneOccluder`, 4036 to 4104 bytes with the right frame), and in `COcclusion::IsPositionOccluded`
the parameter `Pos` is stored to the stack only after the `NumActiveOccluders == 0` test (ours stores it on entry,
with 8 more bytes of frame): `CalcScreenCoors(CVector(Pos), ...)` gives both. Locals passed to the same function
(`IsEntityOccluded`'s `Coors`, `ProcessLineSegment`'s `CoorsPoint1`) go by address, with no copy.
