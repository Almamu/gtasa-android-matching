# A counted loop with no entry test in the original

Family: 4.5

**Symptom:** the original enters a `for (i = 0; i < n; i++)` loop straight away (only the `cmp i, n; bne` at the
bottom), where ours first tests `n` (`cmp n, #1; blt`) and is longer.

**Try:** look for an early return on `n` near the start of the function (the line table shows a `cmp n, #k` right
after the prologue): it tells clang the loop runs at least once. `CPedGroupPlacer::PlaceChatGroup` and
`PlaceRandomGroup` matched once they started with `if (iGroupSize < 2) return false;`.
