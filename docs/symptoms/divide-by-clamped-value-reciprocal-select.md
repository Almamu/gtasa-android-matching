**Symptom:** a vector or value divided by a clamped divisor. The original compares the divisor with the bound and
selects between the bound's reciprocal (a literal-pool constant such as 100.0f for 0.01f) and `1/x` (`vdiv`, then
`it lt; vmovlt`). Ours divides once by a `Max`/ternary-selected value and is shorter.

**Try:** two divisions in an `if`/`else`: `if (t < 0.01f) v /= 0.01f; else v /= t;` (`CCutsceneObject::ProcessControl`).
`Max` in either argument order, a ternary and a clamped local all give the single division.
