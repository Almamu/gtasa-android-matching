**Symptom:** the original clamps with a `vmax.f32`/`vmin.f32` pair (`vmax d16, d1, d3; vmin d1, d16, d4`) where ours
compares with `vcmpe` and selects with an `it`/`vmovlt` for one bound (or computes the bounds in another order).

**Try:** two separate `if`s, `if (d < 0.0f) d = 0.0f; if (d > 1.0f) d = 1.0f;` (`FindClosestPtOnLine` in
`fxInfo.cpp`). Nested ternaries and `else if` don't give the pair.
