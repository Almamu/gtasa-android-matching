# One stack slot too many around an operator call

Family: 4.9

**Symptom:** ours reserves 16 more bytes of stack; the original passes an operand temporary
(`objCol.GetBoundBoxMax() - objCol.GetBoundBoxMin()`) and later reads the result from the same slot, copying the
call's result into it (`vldr d16, [sp]; ... vstr d16, [sp, #0x10]`).

**Try:** the operand was the local itself: `CVector vecCentre = objCol.GetBoundBoxMax() - objCol.GetBoundBoxMin();
vecCentre = GetMatrix() * vecCentre;` (`CObject::SpecialEntityPreCollisionStuff`; the inlined `operator-`'s call line
is the local's declaration line).
