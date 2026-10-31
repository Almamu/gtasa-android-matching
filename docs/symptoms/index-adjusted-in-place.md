# An index adjusted in place instead of `x - 1` at each use

Family: 4.7

**Symptom:** an array grow computed as `x - n + 1` (a `sub` then `add #1`) where ours has `x - n`; the line table
has a row (`x--`'s column) between the test and the grow.

**Try:** decrement the variable once (`detailIndex--;`) and use it directly: `if (detailIndex >= arr.n())
arr.AddZeroed(detailIndex - arr.n() + 1); arr[detailIndex] = ...`. `TextureDatabaseRuntime::Load` (the
`if ((detailIndex = ...IsDetailTexture()))` block, lines 1473-1482).
