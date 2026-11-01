# A block inside an else-branch placed elsewhere: the branch was an else-if with the shared call repeated

Family: 4.2

**Symptom:** the code is the same instruction for instruction, but one block inside an `else { if (...) {...} f(); }`
sits somewhere else in the original (with a different register for a value it reloads), the call `f()` after it is
at line 0 (shared by several paths), and the line table's column for the inner `if` says it's an `else if`: its
condition starts at the column `else if(` or `else if (` would give at the outer `if`'s depth, not one tab deeper.

**Try:** `else if (...) { ...; f(); } else f();`: the repeated call is tail-merged by branch folding, so the code is
the same, but the CFG block placement sees has another shape. `CWeapon::DoBulletImpact` (#196) matched this way
(20 bytes short before): the object case's `if (!bInfiniteMass && m_fCollisionDamageMultiplier < 99.9f)` at line 1866
has its condition at column 14, `else if(` at 5 tabs, where the `if (damage >= 200)` it belongs to is; its body's
`if`s at 6 tabs; and the `ObjectDamage(50.0f, ...)` call that all paths reach is line 0, with 23 lines without code
before the next statement (room for the repeated call). Written as `else { if (...) {...} ObjectDamage(...); }` the
`!GetIsStatic()` force block followed the `AddToMovingList` path; with the call in both arms it follows the
tail-duplicated test, as in the original.
