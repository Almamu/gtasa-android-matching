# A local copied from an earlier value instead of recomputed

Family: 4.6

**Symptom:** One float multiply has its operands the other way round (`vmul s0, s0, s20` where the original has
`vmul s0, s20, s0`), the line table's columns show the source writes them in our order, and the same expression in
a sibling function matches. Rewriting the expression, reassociating it or declaring the other operand elsewhere
changes nothing. `-print-after-all` shows Reassociate keeping our order: the term built from an earlier local (a tile
index copied from the function's start) ranks below the other operand, whose loads come after a store (here
`float fRatio = 1.0f;`, address-taken) that keeps EarlyCSE from reusing the function's first loads.

**Try:** Recompute the local where the block declares it instead of copying an earlier one:
`int32 StartTileX = CMaths::Floor(vecStart.x / 50.0f + 60.0f);`, not `= nStartX;`. The `floorf` call is `readnone`,
but its argument's load can't be reused across the store, so the call stays until GVN (after Reassociate) merges it
with the first one. Until then the term ranks from the block's own call and Reassociate puts it second. No code is
left behind. `CWorld::ProcessLineOfSight` matched this way. `GetIsLineOfSightClear`, which has no such store, matches
either way. A cheaper test of the idea is an empty loop before the line (`for (...) {}`, deleted after Reassociate).
It gives the same bytes, but it isn't a source shape.
