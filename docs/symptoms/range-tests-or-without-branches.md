**Symptom:** a function returning whether a value is in any of several ranges computes every range test into a
register (`subw`, `cmp`, `it lo`, `movlo #1`) and ORs them together without a branch in the original; ours branches out
of the chain as soon as one test is true (and is much smaller).

**Try:** the ranges joined with `|` instead of `||` (`IsRemovedTrack` in `AERadioTrackManager.cpp`, 15 ranges). Where
the function is inlined into a loop condition, the backend still splits the `|` into one branch per range, so the
inlined copies look short-circuited in both.
