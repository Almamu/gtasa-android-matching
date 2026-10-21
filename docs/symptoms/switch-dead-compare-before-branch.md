**Symptom:** a switch's range checks end with a compare whose result nothing uses (`cmp r0, #0x3a; b false`), or
its clusters split where ours has one (`[16..55]` and a separate check up to 58).

**Try:** the original's case lists: the compare is what's left of a jump table's range check on a path where every
case gives the same result. `CDarkel::CheckDamagedWeaponType` has a melee switch (0..15 true, 16..55 false) with
no `break` after it, so the types it doesn't list fall through into the any-weapon switch, which lists every type
but `WEAPONTYPE_ANYMELEE` and `WEAPONTYPE_ANYWEAPON`. List the false cases explicitly too: without them clang
builds a bit test instead of the `tbb` table.
