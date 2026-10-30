# A constant hoisted into a register where the original reloads it

Family: 4.2

**Symptom:** A loop that calls a function only when an earlier test passes keeps one of the call's constant
arguments (`movw r8, #0xcccd; movt r8, #0x3e4c` for `0.2f`) and a `-1` in callee-saved registers, so the frame is
8 bytes bigger and the registers are shifted. The original loads the constant at the call. The two functions are
the same size.

**Try:** Split `if (Call(...) && x < best)` into two nested `if`s, `if (Call(...))` then `if (x < best)`. The line
table shows them on separate lines with increasing indentation (column of the second `if (` condition one tab
further in). `CPickups::PictureTaken` matched this way. Writing `x < best && Call(...)` was closer but still
different.
