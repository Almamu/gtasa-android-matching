# A float constant one ulp off in the literal pool

Family: 4.6

**Symptom:** everything matches but one literal-pool word: the original's constant is one ulp below (or above) the
round value ours has, e.g. `0x3f199999` (0.59999996) where ours has `0x3f19999a` (`0.6f`).

**Try:** the constant is a difference (or sum) of two float literals that clang folded in float: `/ (0.9f - 0.3f)`
instead of `/ 0.6f`. Look for the other constants of the expression nearby (`CRadar::DrawMap`: the range is
`(fSpeed - 0.3f) * 170.0f / (0.9f - 0.3f) + 180.0f`).
