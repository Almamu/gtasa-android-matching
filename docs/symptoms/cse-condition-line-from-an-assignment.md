# A condition's instruction on an earlier line with no branch is an assignment the DWARF lost

Family: 4.11

**Symptom:** the original computes part of a test (`orr r10, r9, #1` for `t == 6 || t == 7`) on a line that has no
branch and no other code, and the compare that uses it (`cmp.w r10, #7`) sits on the next `if`'s line; ours puts
both on the `if` line. The same register is tested again further down, and the local you'd expect to hold it is
`DW_AT_const_value 0` (or has no location at all) in the DWARF.

**Try:** assign the test to the local on that line (`IsCloudSlot = tempOptionLoop == 6 || tempOptionLoop == 7;`) and
use the local where the later test's columns fit its name. EarlyCSE/GVN keep the first copy of the expression, so the
`orr` takes the assignment's line; the local's own dbg.value refers to a `zext` that dies once every `if (local)` folds
back to the compare, so its location list keeps only the initial constant. `CMenuManager::DrawStandardMenus` (line
1100; the colour test at 1169 is `else if (IsCloudSlot && OptionLoop != CurrentOption)`). No byte change on its own.
