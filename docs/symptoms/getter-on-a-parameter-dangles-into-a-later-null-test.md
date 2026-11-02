# An inline getter on a stack parameter dangles its `this` into a later null test

Family: 4.11

**Symptom:** a null test of a stack-passed pointer parameter is `cbz` in the original and `cmp rN, #0; beq` in ours,
far from any use of the pointer; `-S` shows a `@DEBUG_VALUE: <getter>:this <- rN` between the compare and the branch,
for an inline getter called on that parameter in another branch of the function.

**Try:** the getter's `this` dbg.value dangles (the parameter isn't in the block's node map) until the next block that
reads the parameter (the `cbz-blocked-by-a-dangling-dbg-value` row of §4.11). Read the member directly when the
columns allow it: `CWeapon::FireInstantHit`'s `((CPed *)pTargetEnt)->GetMoveSpeed()` (IK branch) blocked the water
test's `pTargetEnt ?` cbz; `->m_vecMoveSpeed` has the same columns (both are 16 characters) and no inline, and matched.
