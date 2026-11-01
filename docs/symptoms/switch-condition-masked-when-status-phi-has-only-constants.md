# An `and rX, #0xf` before a jump table on a loop's status variable

Family: 4.1

**Symptom:** a file parser's `switch (status)` (status set to enum constants by keyword tests in the same loop)
starts with `and r1, r8, #0xf` before the `sub`/`cmp`/`tbh` in ours, and nothing in the original; ours also folds
all the keyword tests' first characters into one jump table where the original has two (or more) smaller ones.

**Try:** the keyword tests' shape from the line table's columns: in `CFileLoader::LoadScene` (#137) the first test
is its own `if(` (column 7 at three tabs, line 2266) and the rest an `else if(` chain (column 12) starting at the
second; with that the mask and the single jump table both went (1796 → 1740 bytes, the original's size). The mask is
InstCombine's `visitSwitchInst` shrinking the condition to `i4` when `computeKnownBits` proves its leading zeros:
on a phi it only looks one level into the incoming values, so a status phi of constants (and itself) is narrowed
and one with another phi or select among its incoming values isn't (unconfirmed which value the independent `if`
adds; `-print-after-all` shows the `trunc ... to i4` from the first `Combine redundant instructions`).
