# Constant times a select of constants comes out as a select of products

**Symptom:** the original's literal pool holds rounded products such as `0x41c53334` (29.0f * 0.85f) where a
hand-computed constant (`24.65f`, `0x41c53333`) is one bit off; or one site multiplies a `0.85`/`1.0` select by the
constant while the rest select precomputed constants.

**Try:** write the factor as a select and multiply: `29.0f * (IsWideAspect() ? 0.85f : 1.0f)`. Clang folds
`C * select(c, A, B)` into `select(c, C*A, C*B)` with correctly rounded products; where an identical call is hoisted
out of two branches (Update's size checks in `CAdjustableHUD`), the select stays unfolded and is multiplied after.
