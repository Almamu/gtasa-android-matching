# A wrap-around index is a modulo

Family: 4.5

**Symptom:** arm64 keeps `C + 1` as a 64-bit counter shifted left by 32 (`asr x8, x25, #32`) and tests the wrap with
a count-down `subs`/`csel` where every ternary spelling of `C + 1 == N ? 0 : C + 1` gives a widened counter and a
`cmp`/`csinc`.

**Try:** `(C + 1) % NumPoints`: the `srem` folds into the same select later, after the loop has been strength-reduced
(`CGameLogic::IsPointWithinLineArea`; the call and the count's `add` share one row, so it was `if (Test(...))
NumTimesLineCrossed++;`). Both builds match.
