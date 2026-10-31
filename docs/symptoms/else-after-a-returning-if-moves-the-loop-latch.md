# Bool call tests inside a loop come out with the other polarity

Family: 4.8

**Symptom:** inside a loop, two `bool` call tests have the other polarity from the original. One is an `&&` operand
(`cmp r0, #1; bne` in the original, `cmp r0, #0; beq` in ours) and a later plain test (`cbz` in the original,
`cmp r0, #1; bne` in ours). The tests and branch targets are otherwise the same. In IR, the loop's backedge block
(the one LoopSimplify creates) sits after another block: after the first test in ours, after the last test in the
original. Moving that block in the optimised IR and compiling with `-disable-llvm-passes` gives the original's
polarities.

**Try:** the shape of the body around an early `return`. In `CTaskComplexWalkRoundBuildingAttempt::ComputeRoute`
(TaskCollisionResponse.cpp), the rest of the loop body after `if (LOS(v1, target)) { Add(v1); m_bRouteComplete =
true; return; }` had to go in an `else { ... }` block. Without the `else`, the backedge block is placed after the
`LOS(v1, v2) && LOS(v1Prime, v2Prime)` test, so both tests flip. `continue`-based shapes reached the original's
size but changed the registers everywhere.
