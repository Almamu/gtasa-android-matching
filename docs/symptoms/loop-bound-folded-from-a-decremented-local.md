# Loop bound folded from a decremented local

Family: 4.5

**Symptom:** One of several alike loops compares its counter *before* the increment with `raw - 2` (`cmp r6, r4; bge`
at the top, `adds r6, #1` in the body), where `raw` is a field loaded at the start of the function and spilled all
the way (`str r4, [sp, #0x34]` ... `ldr r0, [sp, #0x34]; subs r4, r0, #2`); its sibling loops compare the incremented
counter with `top = raw - 1`. Ours treats all the loops alike, is shorter and has a smaller frame (one value fewer
live, so the counter and `top` stay in registers where the original spills them).

**Try:** A separate bound expression for that loop. InstCombine folds `(x + 1) < (raw - 1)` into `x < raw - 2` only
when the bound's `add` has a single use, so `currY < top` (with `top` used everywhere) never folds. In
`Interior_c::Kitchen_FurnishEdges` it was `top--;` before the third loop and `currY <= top` in it (`currY <= top - 1`
compiles the same). The line table told: a row for the line of `top--` at the `ldr`/`subs` before the loop, with the
column of the `--` (a unary or binary operator's row takes the operator's column).
