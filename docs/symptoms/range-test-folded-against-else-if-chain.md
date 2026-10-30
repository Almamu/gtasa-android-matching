# A range test in the last `else` comes out as one signed compare

Family: 4.2

**Symptom:** after an `else if (i < 63)` chain, the original tests a range as `sub r0, i, #63; cmp r0, #82` (both
bounds, unsigned), and computes `i - 63` a second time for the call that uses it (`movw #0xffc1; add; uxth`). Ours
either reuses the range test's `i - 63` (written as `(unsigned)id < 82`) or, written on `i` or as `id >= 0 && id <
82`, drops the lower bound and gives a signed `cmp i, #145`: InstCombine folds `i >= 63` to true against the
dominating `i < 63` branch (it does that only when the compare's block has that branch as single predecessor).

**Try:** look for a redundant check one level up. In `DoProfileStats` (`src/Code/FrontEnd/Telemetry.cpp`) the line
table put `int id = i - 63;` one indentation level deeper than the `else`, with no code on the line between: a
redundant `if (i >= 63)` around the block. InstCombine folds that one first, the branch on a constant no longer
matches the dominating-compare pattern, and `id >= 0 && id < 82` becomes the original's range test at the `&&`'s
column, with `id`'s own subtraction left for the call.
