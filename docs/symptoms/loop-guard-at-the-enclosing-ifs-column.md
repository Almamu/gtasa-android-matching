# A loop's guard sits on the enclosing `if`'s line, at its condition's start column

Family: 4.11

**Symptom:** the bytes match, but the line table differs around a loop nested in an `if`: the original's guard
(`ldrsb r1, [rB, #n]; cmp r1, #1; blt skip`) belongs to the `if`'s line, the load at the member's column and the
compare at the condition's start (the column right after `if(` or `if (`), next to the `if`'s own test (`lsls`
at an `&&`'s column); ours puts the guard on the `for` line, at the `for`'s column.

**Try:** the `if` has one more term that repeats the loop's guard, `if (p->bFlag && p->n > 0)`: the last term of an
`&&` chain takes the condition's start column, and the loop's own guard (`0 < p->n`) is folded into it, so its code
is the same either way. `CCollision::ProcessColModels` (line 6158) has it: the guard at column 5, the `n` load at 49,
the `&&` at 35 (`> 0` against `!= 0` unconfirmed: InstCombine folds `n != 0 && n > 0` into `n > 0`, so both give
these bytes).
