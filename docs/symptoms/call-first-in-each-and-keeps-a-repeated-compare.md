# A repeated compare kept by putting the call first in each `&&`

Family: 4.2

**Symptom:** the original tests the same integer twice, `cmp r4, #4; bne` and later `cmp r4, #4; beq`, around one
loaded global (`CWeather::Rain` from an inlined `IsRaining()`); ours tests it once and is 12 bytes shorter. Written
`(t == S && IsRaining()) || (t != S && !IsRaining())`, the second `t != S` is in the region the first compare's
branch dominates, InstCombine makes it the same `icmp` as the first and EarlyCSE folds it.

**Try:** the call first in both `&&`s: `(CWeather::IsRaining() && iEffectType == QT_SHELTER) ||
(!CWeather::IsRaining() && iEffectType != QT_SHELTER)` (`CAttractorScanner::AddEffect`, which then matches). The
line table's `&&` columns (28 and 85 on line 778) fit this order exactly and not the other.
