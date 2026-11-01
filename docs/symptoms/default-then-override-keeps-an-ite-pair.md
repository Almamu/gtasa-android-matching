# An ite pair where ours has a select: assign the default before the if

Family: 4.2

**Symptom:** the original sets a small local from a condition as `ite lt; movlt r3, #32; movge r3, #16` (the second
`mov` at line 0), joining the block that uses it directly; ours hoists one constant (`movs r3, #16` ...
`it lt; movlt r3, #32`), a select.

**Try:** `x = 16; if (cond) x = 32;` instead of `if (cond) x = 32; else x = 16;`. With the if/else, SimplifyCFG sinks
the two stores into the if's own join block as a phi of two values and turns it into a select; with the default
assigned first, the inner join is an empty block that merges into the outer one, the phi there has three entries
and no select is made, so if-conversion builds the ite pair late. In `CWeapon::DoBulletImpact` (`Weapon.cpp`, the
head-shot `magBlood`).
