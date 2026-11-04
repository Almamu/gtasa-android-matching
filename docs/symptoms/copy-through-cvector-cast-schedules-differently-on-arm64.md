# Copy through a CVector cast schedules differently on arm64

Family: 4.9

**Symptom:** a 12-byte vector copy matches on armv7, but on arm64 the second load comes after the first store (`ldr w8;
str w8; ldr x8; str x8` where the original has both loads, then both stores), same size, one line.

**Try:** the implicit conversion instead of a cast: `posn = pMatrix->pos;` (through `CVector(const RwV3d &)`), not
`posn = *(CVector *)&pMatrix->pos;`, `*(RwV3d *)&posn = ...` or a `memcpy`. All of them match on armv7, only the
conversion on arm64. `CVehicleModelInfo::GetWheelPosn`.
