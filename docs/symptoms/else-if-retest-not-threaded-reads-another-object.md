# An else-if retest the original doesn't thread reads another object

Family: 4.2

**Symptom:** `if (a->field && f > 20.0f) ... else if (a->field >= 20)`: the original's `cbz` for `field == 0` lands
on the else-if's `cmp #20` (or a reload, then the `cmp`) instead of skipping it, and ours goes straight past the
else-if: GVN propagates `field == 0` into a phi on that edge and the second JumpThreading threads it. The code around
is otherwise the same, but the CFG difference moves blocks elsewhere in the function.

**Try:** check which register or object the else-if reads: in `CPhysical::ProcessCollisionSectorList`'s object/vehicle
branch the else-if loads `[r11, #0x148]` (pEntity, the vehicle) while the first test loads `this`'s field, a
copy-paste in the original (`((CObject *)pPhysical)->m_nCollisionDamageEffect >= 20`; the member's column 40 is 24
characters, `((CObject *)pPhysical)->`, after the `else if(`). Where both tests read the same object, the first test
written field-first (`field && f > 20.0f`, folded into one `and i1` and split again with the float test first, the
second piece on line 0 at the `&&`'s column) also stops the threading: the else-if then has a single predecessor
edge that knows nothing about the field.
