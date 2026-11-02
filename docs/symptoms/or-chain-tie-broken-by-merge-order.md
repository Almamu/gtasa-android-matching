# An `||` chain's tests come out in another order: a Reassociate rank tie decided by SimplifyCFG's merge order

Family: 4.2

**Symptom:** the tests after an `||` chain's first block come out in another order (`CompareRequest`: a < sorted,
a > end, b < sorted, b > end, where the original has b > end, b < sorted, a > end). No order of the terms, cast or
nesting changes it. `-print-after-all` shows SimplifyCFG merging the chain top-down into `or(or(t2, t3), t4)`, and
Reassociate giving t2 and t4 the same rank (both use the same load). Its leaf order lists the root's direct leaf
first, and ties keep that order, so t4 goes first.

**Try:** build the tree the other way round before Reassociate, `or(t2, or(t3, t4))`, so t2 is the root's direct leaf:
`t1 || (t2 | (t3 | t4))` matched `CompareRequest` (FAKEMATCH, #1381). A `|` after t1 too, or all `|`, changes the block
layout. Look for the natural form that gives the same tree.
