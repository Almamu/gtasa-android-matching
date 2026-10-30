# A MAX(lo, MIN(hi, x)) macro clamp repeats a compare

Family: 4.6

**Symptom:** the original clamps with branches: it tests the upper bound, then the lower bound, then compares with
the upper bound again for a select (`bgt`, `blt`, a recompare, `it le`). `CMaths::Clamp`, `Min(Max())`, ternaries
and if/else chains give `vmin`/`vmax` or other branch shapes; every compare of the clamp has the same column.

**Try:** the `MAX`/`MIN` macros from Maths.h, nested so the inner one is evaluated twice:
`MAX(0.0f, MIN(0.1f, x))` (`CAutomobile::PreRender`'s combine harvester, line 7896). One shared column for the whole
clamp is the sign of a macro. Likewise `MIN(1.0f, MAX(-1.0f, v))` before an `asin` in `UpdateWheelMatrix`.
