**Symptom:** an `int` is clamped and then converted to float. The original selects the integer
(`cmp #20; mov; it ls; movls #20`) before the `vmov`/`vcvt`, where ours folds the clamp into the conversion's uses
(or compares after the call that follows).

**Try:** a ternary assignment, `n = n > 20 ? n : 20;`, instead of `if (n < 20) n = 20;` or `if (n <= 20)`
(`CPopCycle::UpdatePercentages`, the riot minimum). A float `Max` was further off.
