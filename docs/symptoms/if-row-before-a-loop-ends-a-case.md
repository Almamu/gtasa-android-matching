# An if row before a loop ends a case block

Family: 4.11

**Symptom:** a `switch` case that sets an index and then walks a list: in the original, the case block's last row
(the branch into the loop, with the loop's start address computed under it) has its own line and column, a line or
two before the loop's row, and the loop's row is less indented than the case's statements. Ours puts that branch on
the loop's own row.

**Try:** the loop isn't in the case. The case only sets the index (`Index = Value & 0x3fff; break;`, with `Int32
Index = -1;` before the switch, as `Index`'s location list starting at the constant -1 says) and the loop follows the
switch in `if (Index != -1) { while (...) ... }`: the `if`'s condition column is that row, and jump threading folds
the test into the case, so the case's branch keeps the `if`'s location. The loop body's depth then also tells how
it was written (`CWaterLevel::TestLineAgainstWater`: a `switch` of its own around a braced `case 1:` block, like the
outer one). In that function the move changed no code by itself; the matching change was an empty case label
(`empty-case-label-sets-spill-choices.md`).
