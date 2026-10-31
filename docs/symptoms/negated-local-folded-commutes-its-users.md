# A negated local folded away commutes the arithmetic that uses it

Family: 4.6

**Symptom:** a few `pos + dir * len` lines come out with both the multiply and the add commuted
(`vmul s0, s28, s0` where the original has `vmul s0, s0, s28`, then the add's operands swapped too), while a
neighbouring line of the same shape matches. Reassociate's load ranks say the original loaded `len` after `dir`
and `pos`, but the line table puts its load at its declaration, before them. The local has
`[no location]` in the original's DWARF while its twin has a register, and the call that feeds it starts one column
later than the twin's (`float CarLengthRear = -GetColModel()...` against `float CarLengthFront = GetColModel()...`).

**Try:** negate the local at its declaration and subtract where it's used: `float CarLengthRear =
-GetColModel().GetBoundBoxMin().y;`, then `RearPoint.x = GetPosition().x - VecAlongLength.x * CarLengthRear;` and
`CarLengthFront + CarLengthRear` in the later divisions. InstCombine folds the negation into new instructions it
builds in its own operand order, and the dropped negation takes the local's debug value with it.
`CBike::PlaceOnRoadProperly` matched that way.
