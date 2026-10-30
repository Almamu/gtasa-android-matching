# Float multiply operands commuted in one branch only

Family: 4.6

**Symptom:** three branches compute `(a + b) * scale`, and the original sinks the three multiplies into one shared
`vmul s0, s2, s0` (scale first). Ours has one branch multiplying on its own with the operands the other way round
(`vmul s0, s0, s2`), so the function is 4 bytes longer. Swapping the operands in the source does nothing.

**Try:** count Reassociate's ranks. It commutes an `fmul`/`fadd` (no fast-math needed) only when the right operand
ranks lower. Loads and calls get increasing ranks in IR order, and any other instruction gets its operands' highest
rank + 1. With equal ranks the source order stays. Here the scale was a select of two loads made after the edge's
loads, so it tied with the sum. In `CFont::GetCharacterSize` the original evaluated the call, then the scale, then
the edge: `Width = GetJapaneseWidth(...); Width = scale * (Width + edge);`. That needed a separate statement
(FAKEMATCH #669); the original's single line and column suggest a macro.
