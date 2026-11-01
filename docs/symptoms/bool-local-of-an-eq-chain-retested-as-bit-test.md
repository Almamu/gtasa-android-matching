# A bool local made of an `==` chain is retested as a bit test where it stands alone

Family: 4.8

**Symptom:** the original keeps a bool local such as `bool bMoving = (s == A || s == B || s == C);` as an `orr` of
compares in some places, but elsewhere reloads the state and tests it again with a bit test (`cmp rX, #7; bhi L;
lsl; tst #mask; beq L`), where ours `and`s the bool into the condition. Ours may also be smaller or larger by a few
dozen bytes, with the same calls.

**Try:** the bit test is SimplifyCFG's `SimplifyBranchOnICmpChain` making a switch of a branch whose whole condition
is the bool (the last term of an `&&` chain, kept in its own block). Read its branch targets before anything else:
a jump to the body on a *clear* bit means the source tests `!bool`. `CEventHandler::ComputePedCollisionWithPlayerResponse`
had `&& bBudgeOutOfWayOfPlayer` in its three gang-follower conditions where the original has `&& !bBudge...`; with
the polarity fixed the bit tests and two missing `LookAt` calls came back (2456 to 2608 bytes, idiff ratio
0.34 to 0.50), and the operand order of the next `else if`'s `!(bBudge && pTaskActiveSimplest)` then gave the
original's frame (ratio 0.71).
