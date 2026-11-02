# Chained assignment from two `=` columns on one line

Family: 4.11

**Symptom:** a matching function has an inlined `operator=` (or another inlined helper) that the original's DWARF
doesn't list, and one source line of the original holds two columns that both fall on `=` signs at its depth (a
store at the first, the address load at the second).

**Try:** a chained assignment to the members, `v.x = v.y = 0.0f;` instead of `v = CVector2D(0.0f, 0.0f);`. In
`CRadar::InitFrontEndMap` (#1031) line 478's columns 21 and 42 are the two `=` of
`vec2DRadarOrigin.x = vec2DRadarOrigin.y = 0.0f;` at one tab; the code is the same and the extra inlined call goes.
Likewise a missing inlined `CVector2D::ConvertTo2D` at a call's column (`DrawMap`, column 45 at two tabs) is an
explicit `CVector2D::ConvertTo2D(...)` around the argument.
