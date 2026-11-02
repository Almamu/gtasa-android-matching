# A register test on the same column as the load test that follows it was written after it

Family: 4.2

**Symptom:** A big loop function is off by a few dozen bytes, all of it register allocation, spills and block
layout; the logic matches branch by branch. Inside a loop, an `if (flag && ... && ...)` tests the flag, then a
register compare (`cmp rN, #0x1e; bgt`), then a value loaded through a pointer (`ldrb; cmp #2; bhi`), and the line
table puts the register compare, the load and its compare all on one column (the second `&&`, at the start of a
continuation line). An add our condition computes (`n + 1 < 32`) is attributed to a later `n++` statement in the
original.

**Try:** Write the load test before the register test, `bReturnAllCollisions && pSphere->m_data.m_nPieceType <= 2 &&
nNoOfCollisions < 31`: SimplifyCFG merges the cheap compare into the load test's block as one `and`, whose branches
come out register test first, and the test needs no `+ 1` (the `n++` keeps its own add). Written in the code's order
the blocks and their probabilities differ and the whole function's allocation moves. It extends §4.2's "move the
*loading* test earlier" row; here it was found by a branch-weight sweep over the IR (`!prof` on each branch in turn,
then 3:1 weights), which pointed at the loop's merged branch and fixed the early allocation before any source change
did. `CCollision::ProcessColModels` (Collision.cpp, 6304 to 6340 bytes, matching).
