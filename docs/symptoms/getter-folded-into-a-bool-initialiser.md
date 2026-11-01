# A test re-read after a call, and its fallback laid out of line: the test was part of a bool's initialiser

Family: 4.2

**Symptom:** `if (bUse && GetAreaCode() == 0) { ...; call(); ... } if (!bUse || GetAreaCode() != 0 || bFailed)
fallback();` reloads the area code after the call and merges the second test into an `or`, so the fallback is laid
out after the first block; the original falls from the area test straight into the fallback and never reloads it.

**Try:** look for the getter's inlined call in the DWARF: in `CPed::PreRenderAfterTest` (#154) `GetAreaCode` is
inlined at line 7199, the declaration of `shouldUseRealTimeShadow`, so the area test is part of its initialiser
(`= (... == 2 || ...) && GetAreaCode() == 0;`, the `&&` column fits) and the later tests are `if
(shouldUseRealTimeShadow)` and `if (!shouldUseRealTimeShadow || realTimeShadowFailed)`. A flag whose location list
only holds constants (`realTimeShadowFailed`: const 0, then const 1) is set with `if (...) flag = true;`, not
`flag = (...)`. With two `||`/`&&` operand-order fixes from the columns this took the function from 0.84 to 0.96.
