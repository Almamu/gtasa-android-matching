# A test with two alloca loads is merged last in an or-chain

Family: 4.2

**Symptom:** an early-return chain of tests comes out in another order, or with two tests if-converted together
(`itt ls; ldrdls; cmpls`), and no spelling of the conditions (one `||`, separate ifs, `&&` around the body)
changes it: Reassociate sorts each merged `and`/`or` of `i1`s by operand rank (arguments rank by position), so the
tests SimplifyCFG merged early come out in argument order, not source order.

**Try:** the order of the tests in the chain. The first SimplifyCFG runs before SROA, when each test still loads its
variables from allocas, and `FoldBranchToCommonDest` allows one bonus instruction: a test with two loads (`keyLo >=
keyHi`, both stack arguments) can't be merged into its predecessor then, but the test after it can be merged into
it. `_rxSelectionSort` (p2resort.cpp): `elements == NULL || offset + 4 > size || keyLo >= keyHi || numElements < 2`
keeps the key offset test on its own branch and gives `numElements < 2` then `keyLo >= keyHi` (line 0, the split
`and`'s second branch), as the original; with `numElements < 2` before `keyLo >= keyHi` the numElements test merges
with the key offset's and Reassociate puts it first.
