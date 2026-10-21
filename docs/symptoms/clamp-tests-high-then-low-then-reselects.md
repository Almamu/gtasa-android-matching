**Symptom:** a value clamped to `[-k, k]` is tested three times in the original: `> k` (branch), then `< -k`
(store `-k`), then a select of `x` or `k` (`it le; vmovle`) on both remaining paths; ours tests twice, or uses
`vmin`/`vmax`.

**Try:** the clamp as a macro-style double ternary on the expression itself, upper bound inside:
`m_fPitchControl = ((x) > 2.0f ? 2.0f : (x)) < -2.0f ? -2.0f : ((x) > 2.0f ? 2.0f : (x));` with `x` the full
expression (`CHeli::ProcessControlInputs`). `CMaths::Min`/`Max` give `vmin`/`vmax`, and `MAX(MIN(x, 2), -2)` with
`Maths.h`'s `MIN` tests `<` where the original has `<=`.
