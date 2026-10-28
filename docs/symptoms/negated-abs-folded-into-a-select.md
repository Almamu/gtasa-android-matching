# Negated absolute value folded into a select

Family: 4.6

**Symptom:** the original computes `vabs` then `vneg` of it on a path where the sign is already known, and the
branches share that block; ours picks the value itself (or `vneggt`/`vmovlt` selects) and the layout differs.

**Try:** `-CMaths::Abs(x)` (`fabsf`) instead of `-ABS(x)`: with the macro, clang knows `-ABS(x)` is `x` once
`x < 0` was tested and folds it away (`CPlayerPed::EvaluateNeighbouringTarget`).

**Also:** the other way round. The original takes `vabs` in one condition. Then, in an `else if` comparing the
same values, it takes `vneg` and `vmovlt`, and it doesn't speculate the first condition's `vabs` above its branch.
Ours, with `CMaths::Abs` everywhere, hoists every `vabs` and can come out 20 bytes short.
- **Try:** `ABS()` (the ternary macro) for all of them.
- **Where:** `CCollision::IsStoredPolyStillValidVerticalLine`'s principal-axis tests matched that way.
