# `||` operand order shows only in the literal pool

Family: 4.1

**Symptom:** a function that matches instruction for instruction except one literal-pool slot: the constant a
cheap test of an `if (a || b || c)` loads sits several entries later (or earlier) in ours, though the tests run in
the same order in both.

**Try:** swap the first two operands of the `||`, checking the line table's columns (the first operand's test takes
the first `||`'s column). Two cheap, speculatable tests are merged into one `or` and split again in the order
InstCombine leaves, so the code order doesn't change, but the source order decides which block, and with it which
constant-pool entry, comes first. `CWeather::RenderRainStreaks` matched with
`if (rainAlpha[i] == 0 || zCoor[i] <= 0 || vec.Magnitude() > 8.0f)` (the `||` at column 25 with two tabs; the
binary tests `zCoor[i]` first), together with the per-component
`vec = CVector(0.1f * Wind * WindDir.x, ...)` (the original has no inlined `operator*` at those lines, and the
`CVector * float` form left one multiply's operands commuted).
