# Int16 loop counter tested in the loop condition is widened

Family: 4.5

**Symptom:** a same-size loop where the original multiplies the `Int16` counter with a plain `mul` (ours `smulbb`)
and its latch compares the old counter with N-1 (`adds r1, r3, #1; cmp r3, #30; mov r3, r1; blt`) where ours
sign-extends the new one and compares it with N (`adds; sxth; cmp #31`). The counter's increment has a row of its
own (`i++`'s column, the `++`) just before the latch test.

**Try:** test the counter in the loop condition rather than through a flag: `while (i < 31 && !bFinished) { ...;
i++; ... }`, not `if (++i >= 31) bFinished = true;` with `while (!bFinished)`. With the exit on the counter SCEV
has a bounded trip count, so IndVarSimplify proves the 16-bit increment can't wrap and widens the counter to 32 bits
(no `sxth` before the multiply, the compare folded to the old value). `CWaterCannon::Render`; the condition's second
operand's column (35 there) tells how long the first is.
