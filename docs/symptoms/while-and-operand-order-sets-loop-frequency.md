# A while's `&&` operands in the other order: same code, other registers elsewhere

Family: 4.5

**Symptom:** a `while (A && B)` loop's code is the original's (A tested before the loop and at its latch, B at the
top), but registers differ far from the loop (arguments kept in a register instead of spilled, an early exit's tail
not shared) and the function is a few bytes off. Branch weights put on the optimised IR show the loop's body is
hotter in the original. In the original's line table, B's load and its branch share one row at B's own start column,
and A's tests are at the `&&` column; ours has B's branch at the `while` keyword's column.

**Try:** the operands the other way round, `while (B && A)`: the instructions stay the same after rotation, but the
loop's branch probabilities change and so its frequencies, and with them register allocation in the rest of the
function. Row columns tell the order: the operand written first has its branch at its own start column, the second
at the `&&` column. `CPathFind::DoPathSearch` (#1195): `while ((pNumNodesGiven[0] < NumNodesRequested) &&
(pBacktrackNode != pTargetNode))`, after it had been tried alone without effect: only together with four other
line-table shapes did it give the original's code. Reapply orders that were tried before once a function's other
shapes are right.
