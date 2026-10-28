# Negated absolute value folded into a select

Family: 4.6

**Symptom:** the original computes `vabs` then `vneg` of it on a path where the sign is already known, and the
branches share that block; ours picks the value itself (or `vneggt`/`vmovlt` selects) and the layout differs.

**Try:** `-CMaths::Abs(x)` (`fabsf`) instead of `-ABS(x)`: with the macro, clang knows `-ABS(x)` is `x` once
`x < 0` was tested and folds it away (`CPlayerPed::EvaluateNeighbouringTarget`).
