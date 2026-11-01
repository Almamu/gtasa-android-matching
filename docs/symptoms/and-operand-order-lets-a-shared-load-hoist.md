# A load hoisted above a branch: the arm's `&&` reads that member first

Family: 4.2

**Symptom:** the original loads a member (`ldr r1, [r4, #0x20]`) before a branch whose two arms both test it, and
its blocks after that are laid out differently (a shared `movs r0, #0` copy block in ours, a tail jump into a
neighbouring block in the original; in `CCam::Process` this also turned a switch table from `tbh` into `tbb`, 60
bytes). The then-arm is `if (flag && member != 0)` with `flag` a bool computed earlier, the else-arm starts with
`if (member != 3)`.

**Try:** swap the `&&` operands so the arm starts with the member: `if (member != 0 && flag)`. Both successors then
begin with the same load and SimplifyCFG hoists it into the branch block (`HoistThenElseCodeToIf`, **unconfirmed**
by a trace; the result is what the original shows). The line table backs it: the branch on `flag` has a column far
right of the condition's start (`CCam::Process` line 755, column 45), so `flag` is the second operand.
`CCam::Process` went from 3744 to 3792 bytes (original 3804), idiff 0.951 to 0.973.
