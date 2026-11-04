# arm64: a loop bound from the size before its last increment

Family: 4.5

**Symptom:** arm64 only: a loop over a filled array runs `and x8, xN, #0xffffffff` iterations of a down-counter
(`sub x8, x8, #1; ... cbnz x8`) with `cmp wN, #1` as its guard, where `xN` is the array's size *before* its last
`Size++`; ours counts `mov w9, w8; sub x9, x9, #1` from the size after it (kept in a stack slot), with an extra copy
of the size alive across the function. armv7 matches either way.

**Try:** the loop bound written as `Size - 1` over `[k + 1] - [k]` (`for (k = 0; k < Size - 1; k++)`) instead of
`for (k = 1; k < Size; k++)` over `[k] - [k - 1]`: SCEV then folds `(Old + 1) - 1` to `Old` and the trip count is
`zext(Old)`. `CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox`'s path lengths matched this way (56 bytes
shorter). That function's original writes its `for`s without spaces (`<` nine columns after `for`), so the line
table's columns don't tell the two forms apart (**unconfirmed** which spelling).
