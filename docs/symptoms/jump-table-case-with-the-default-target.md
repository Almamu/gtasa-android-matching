# A jump table entry that leads to the default's code

Family: 4.1

**Symptom:** the original switches over a small enum with a `tbb`/`tbh` table, and one of the table's entries
jumps to the same code as the `bhi` default. Ours compares and branches for each case instead, because there's one
case too few for a table: a `case X:` label next to `default:` is dropped as redundant.

**Try:** give that case a body of its own that does the same as the default (`case WEAPONSTATE_OUT_OF_AMMO:
StopWeaponEffect(); break; default: StopWeaponEffect(); break;`). The two blocks are different until codegen
merges their identical tails, so the case keeps its table entry. In `CWeapon::Update` (`Weapon.cpp`) this gave the
original's `subs #1; cmp #3; bhi; tbh`. The DWARF lists two inlined `StopWeaponEffect`s where this source has three
(MELEE_MADECONTACT's and the two merged ones); that the merged copy leaves no DIE of its own is **unconfirmed**.
