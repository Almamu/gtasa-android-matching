# A product's operands swapped after a select

Family: 4.6

**Symptom:** `vmul.f32 s0, s2, s0` where the original has `vmul.f32 s0, s0, s2`: a value multiplied by a scale
chosen by a condition, and swapping the operands of the `*`, or using a local for the scale, changes nothing.

**Try:** the condition inside the product, in one expression: `FinalVal = vecTouch.y * (amt < fLowRange ? amt *
fLowRangeMult : amt * fHighRangeMult - fHighRangeVal3) + nAccelerometerModifier;` (`CPad::GetSteeringUpDown`). The
line table puts the select and the multiply on one line; with the scale computed first (an `if`/`else` on `amt` or
a local), the operands come out the other way round.
