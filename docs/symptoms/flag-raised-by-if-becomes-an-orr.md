# A flag raised by an `if` comes out as an `orr` of two compares

Family: 4.8

**Symptom:** the original computes a bool as `orr` of a recomputed compare (`cmp r4, #3; it gt; movgt r2, #1`) and a
second one (`cmp r0, #4; it eq; moveq r1, #1`), the `orr` on the `if`'s line and column; `||`, `|`, `|=` and an `if`
that assigns the `||` all branch or reload.

**Try:** declare the flag from the first compare and raise it in an `if` whose condition ends with the second:
`bool bWasMoving = state >= PEDMOVE_WALK; if (weapon == CHAINSAW && GetTaskFighting() &&
GetTaskFighting()->GetCurrentMove() == 4) bWasMoving = true;` (`CTaskSimplePlayerOnFoot::ProcessPed`).
