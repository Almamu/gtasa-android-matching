# One component of a call's vector argument loaded early, on a line of its own: a dead copy into an unused local

Family: 4.9

**Symptom:** arm64 only: a call takes a member `CVector` by value (`CPointLights::AddLight(0, m_vLocation, ...)`) and
the original loads its `z` first, on a line between the previous statement and the call, then `x` and `y` at the
call's argument column; ours loads `x`, `y`, `z` in order at the call. The `z` load's column is the `=` of an
assignment at the block's depth (`1028:15`, two tabs and an 11-character name), and the DWARF lists a function-scope
`CVector` with no location (`ShadowCoors`).

**Try:** the dead copy, with one component changed: `ShadowCoors = m_vLocation; ShadowCoors.z += 0.5f;` on the line
the column points at. GVN replaces the call's `z` load with the earlier, identical one (it keeps that one's line), the
copy's `x` and `y` are dead earlier and go; the `+=` leaves no code, so its constant can't be read (any value gives
the same bytes). `CFire::ProcessFire` (Fire.cpp, #1851) matched with it; armv7 is unchanged. Without the `+=` (or with
`ShadowCoors.z = m_vLocation.z;`) all three loads stay at the call.
