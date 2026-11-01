# Or of entity type tests keeps only the first accessor

Family: 4.11

**Symptom:** `tools/dwcmp.py` reports an inlined accessor as "extra" in ours and another as "missing" a line later,
in a condition such as `pHitEntity->GetIsTypeVehicle() || pHitEntity->GetIsTypePed()`, while the code is the same:
both versions load the type byte once and test `(type & 6) == 2`. Only the first operand's inlined accessor keeps
the load, so only it appears in the DWARF (an inline that left no instructions isn't listed). The same goes for
`GetType() == ENTITY_TYPE_PED` against `GetIsTypePed()`: same code, but the DWARF names the accessor (`Entity.h:199`
against `:193`).

**Try:** write the operands in the order whose first accessor the DWARF lists, and use the accessor it names
(`CWeapon::FireInstantHit`: `GetIsTypePed() || GetIsTypeVehicle()`, the `||` at the first operand's column;
`CWeapon::DoBulletImpact`: `pEntity && pEntity->GetType() == ENTITY_TYPE_PED`). The bytes don't change; the DWARF
then agrees.
