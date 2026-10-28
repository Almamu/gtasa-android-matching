# Clamp, then a zero test on the unclamped value

Family: 4.2

**Symptom:** after a clamp to zero, the original stores the clamped value (`mov r2, r0; it le; movle r2, #0;
str r2`) but tests the unclamped one (`cmp r0, #1; blt`); ours clamps in place and tests the result, or goes through
a float `vmax`/a conditional store.

**Try:** clamp with an integer `?:` (`x = x > 0 ? x : 0;`) and test `x == 0` rather than `x <= 0`: clang folds
`select(x > 0, x, 0) == 0` into `x < 1` on the unclamped value. `CMaths::Max` is float-only here, and
`if (x < 0) x = 0;` gives a different branch layout (`CWeather::RenderRainStreaks`, lines 1471-1472).
