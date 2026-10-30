# vabs kept before squaring

Family: 4.6

**Symptom:** the original takes `vabs` of a difference and then squares it (`vabs s12, s12` … `vmul s12, s12,
s12`). Ours, with `CMaths::Abs` (`fabsf`), drops the `vabs`, because `fabs(x) * fabs(x)` folds to `x * x`, and comes
out shorter. The function's DWARF lists no inlined `CMaths::Abs`.

**Try:** the `ABS(x)` macro (`x < 0 ? -x : x`). The select only becomes `vabs` at instruction selection, after the
fold. `CCheckpoints::Update` (`x = ABS(x); y = ABS(y); if (x * x + y * y <= ...)`).
