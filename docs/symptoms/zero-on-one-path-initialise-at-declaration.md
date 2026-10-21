**Symptom:** two locals that are set to 0 on one path of an `if` and computed on the other come out in each other's
registers (`vsub.f32 s4, s12, s0` against the original's `s2`).

**Try:** initialise them where they're declared (`float StraightDist1 = 0.0f; float StraightDist2 = 0.0f;`) and drop
the assignments in the `else` (`CCurves::CalcSpeedScaleFactor`, `CCurves::CalcCurvePoint`; both still differ in one
register or operand order and are in `config/nonmatching.csv`).
