# A default set before the chain shares the failing edges

Family: 4.2

**Symptom:** two tests in an `else if` chain whose failures both end at the same default (`avoid = sameGang;`). The
original merges the second test into the first one's block (`tst rA, rB; bne` at the first condition's start column),
and the line table has two `if` conditions some lines apart (the second's final branch carries its own condition
start). Ours, written as two statements with the default in a body after each test, is much shorter: the first test's
`!flag` (a flag made of `x == A || x == B || x == C`) becomes a bit-test switch. Only one condition (`(c ? flag :
true) && p && f(p)`) gave the original's bytes.

**Try:** assign the default before the chain and leave the first test's body empty (`avoid = sameGang; if (...) {...}
else if (gf && sameGang && !flag) { } else if (p && f(p)) { ...; avoid = false; }`). The empty body and the missing
final `else` send both failing edges to the join, so SimplifyCFG folds the second test into the first
(`FoldBranchToCommonDest`) before it can merge the first test into the one before it (`SimplifyCondBranchToCondBranch`
needs that test to reach the second test directly). Matched both copies in
`CEventHandler::ComputePedCollisionWithPlayerResponse` (#1064). The default sits on the one line the line table leaves
free between the enclosing `if`'s brace and the chain.
