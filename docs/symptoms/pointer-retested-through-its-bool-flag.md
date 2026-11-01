# A pointer tested twice in a row: the second test goes through a bool copy of it

Family: 4.8

**Symptom:** the original tests one pointer twice in consecutive blocks, `cmp rX, #0; beq L` and then an `itt ne`
block reusing those flags (`ldrne rY, [rX, #off]; cmpne rY, #0; beq L`), where ours has only the second, if-converted
(`cmp rX, #0; itt ne; ...`), so one block is missing and the following blocks are laid out in another order. The
second block's compare and branch have no line (`file:0`), the mark of the second half of an `&&` that instruction
selection split.

**Try:** the second test is an `&&` that GVN didn't fold away: `if (bFlag && pLoaded)` where `bool bFlag = (p !=
NULL);` was tested in the enclosing `if`, with the load (`pLoaded = p->Get...()`) before it. Written with the pointer
in either test, or as a ternary, GVN removes the redundant test; IR surgery (the inner branch on `and (icmp ne p,
null), (icmp ne loaded, null)`, compiled with `-disable-llvm-passes`) shows the shape, MachineCSE then drops the
repeated `cmp`. In `CEventHandler::ComputePotentialPedCollideResponse` (#116) the outer test is `iMoveState >=
PEDMOVE_JOG && bMovingTarget` and the inner `bMovingTarget && pGangLeader`; that also fixed a block-placement tie
(the avoid case's head placed before the shove case), which `!prof` weights on the switch could only fake by
reordering its compares.
