# Or-operand order that only moves blocks

Family: 4.2

**Symptom:** every block's code matches and the function has the original's size, but two cold blocks far apart are
laid out in the other order (`tools/idiff.py -b`), sometimes with one `cbz` against `cmp; beq`.
`-debug-only=block-placement` shows block placement picking the unplaced block with the higher frequency, and the
blocks it picks wrong are a few percent ahead (`-debug-only=block-freq`: a whole region of the function about 4% too
hot). Somewhere above that region the original has a test whose compare has no line-table row of its own (it sits
under an inline getter's row, and the getter's inlined range ends after the branch), and the test before it branches
at a `||` or `&&` column.

**Try:** the operands of that `||`/`&&` the other way round from the code order: the original merged the two tests
(SimplifyCFG's `or i1`, then Reassociate puts the earlier-loaded test first and instruction selection splits it back,
the second piece without a location), which gives the region other branch probabilities than two separate tests with
clang's zero heuristic, and so other frequencies, with the same instructions. `CTaskSimplePlayerOnFoot::
ProcessPlayerWeapon` (#1232): `(pWeaponInfo->GetWeaponFireType() != FIRETYPE_MELEE || WeaponType ==
WEAPONTYPE_KNIFE)`, though the code tests the knife first. Related rows in §4.2 (`HandleTapToTarget`'s register
allocation, `AttachEntityToEntity`).
