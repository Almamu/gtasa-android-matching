# A struct member reloaded after a call where the original keeps the value in a register

Family: 4.9

**Symptom:** ours stores a computed value into a struct whose address escaped earlier (`vstr s0, [sp, #0x9c]`,
`ScreenCoords` passed to `CSprite::CalcScreenCoors`) and reloads it after the next call (`vldr s0, [sp, #0x9c]`);
the original never stores it and keeps it in a callee-saved register (`s30`, `s19`) across the call. The extra
stores and reloads also shift the float register allocation of everything around them.

**Try:** write the value into a variable whose address doesn't escape, one the DWARF already lists with no
location (an SROA'd array or struct): `triPts[2]` instead of `ScreenCoords` for the co-op arrow's screen position
in `CWeaponEffects::Render` (the line table's columns put an 11-character name on both sides of the `+` in
`triPts[2].x = triPts[2].x + ...`). The DWARF's location list for the escaped struct also has a gap over that code.
