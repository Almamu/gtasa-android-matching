# A path threaded past a shared re-test splits a struct local into halves

Family: 4.2

**Symptom:** the original re-tests a value at a merge (`if (StartNode.IsEmpty() || !IsRegionLoaded(StartNode))` after
`StartNode = FindNodeClosestToCoors(...)`) on every path, including one where an earlier test already decided it, and
keeps the 4-byte struct in one register (`uxth` at line 0 on the merged i32). Ours skips the re-test on that path, so
the two halves SROA made of the struct reach the merge as separate i16 phis, recombined with a `pkhbt` and spilled:
a few bytes more of frame and code (`CPathFind::FindNextNodeWandering`: 968 against 972). `-debug-only=jump-threading`
shows the first jump threading (before InstCombine) with "FOUND condition = i1 false for pred ..." on that block:
LazyValueInfo knows the value from the earlier test because it's the same SSA value.

**Try:** the path must reach the re-test with no other test of the value in between (a `if (X.IsEmpty()) X = ...;`
in front gets threaded for that path, and the re-test then through its edge) and with a value LVI can't relate to
the earlier test: a fresh load (`StartNode = *pCurrentNode;`, which EarlyCSE can't merge with the first load yet
because that one doesn't dominate) or another variable's phi, plus a `goto` past the call. Once InstCombine folds the
merge's phi of truncs into one trunc of an i32 phi, the second jump threading can't thread it either (its operand is
defined in the block). FindNextNodeWandering matched this way (FAKEMATCH, #1075: the line table puts the call one
level deeper).
