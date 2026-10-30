# Integer MIN/MAX against a running value: `cmp x, v; movgt` instead of `cmp v, x; movlt`

Family: 4.7

**Symptom:** `tempLeft = MIN(tempLeft, (int32)Floor(v))` compiles to `cmp r0, sl; it lt; movlt sl, r0` (the result
in the new value's register), where the original has `cmp r10, r0; it gt; movgt r10, r0` (the running value kept,
replaced when greater). The spills and the register assignment around the loop follow.

**Try:** the other argument order, `MIN((int32)Floor(v), tempLeft)` (and `MAX(...)` the same way): the macro's
select then keeps the running value as its false operand. In `CWorldScan::ScanWorld` all six `MIN`/`MAX` calls had
the new value first, which took the function from 0.81 to 0.97 of its instructions aligned.
