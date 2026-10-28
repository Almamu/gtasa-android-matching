# Position copied to a temporary before a call

Family: 4.9

**Symptom:** before a call that takes a `const CVector &`, the original copies an entity's position into a stack
slot (`vldr d16` / `ldr` then `vstr`/`str` to `sp`) and passes that, with a frame a few bytes bigger; ours passes the
address of the matrix's or the placement's position directly.

**Try:** pass a copy, `CVector(GetPosition())`, when the DWARF has no local for it (`CWorld::FindObjectsInRange` in
`CPlayerPed::KeepAreaAroundPlayerClear`).
