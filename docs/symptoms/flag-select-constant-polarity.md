**Symptom:** a value chosen by a flag between 0 and a constant. The original loads the 0 and moves the constant in when
the flag is clear (`vldr s0, =0.0; cmp flag, #0; it eq; vmoveq s0, s_k`, or a two-entry constant table whose
address it bumps with `it eq; addeq r1, #4`); ours does the opposite (`itt ne`, moving the 0 in when the flag is
set).

**Try:** `if (flag) { a = 0.0f; b = 0.0f; } else { a = k; b = m; }` or `!flag ? k : 0.0f` instead of
`flag ? 0.0f : k` (`CExplosion::AddExplosion`'s `noDamage`). When one of the fields is 0 either way, keep it in both
branches: the original's template set it there too.
