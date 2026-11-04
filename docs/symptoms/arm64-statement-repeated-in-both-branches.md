# A statement repeated in both branches

Family: 4.3

**Symptom:** arm64 places a load and an operation before a branch with no line of its own (the row before it
continues), after a load from the branch's own test, where our single statement before the `if` puts them first; or
a block that follows an `if`/`else` appears twice in the line table (two lines, same columns).

**Try:** write the statement in both branches: SimplifyCFG hoists identical leading instructions and drops their
line (`getMergedLocation`), so they land after the branch test's loads (`CDarkel::DrawMessages`:
`TimeExpired = CTimer::GetTimeInMilliseconds();` then `TimeExpired -= TimeOfFrenzyStart;` in both branches). A
block the line table shows twice was written twice: `CPickup::Update` repeats the chosen-weapon test in the
`MonetaryValue` branch and in the `else` (lines 1481 and 1516). A `return` inside the last `else` (no return after
it) lets both `return p->m_refId` sink into one block (`FurnitureSubGroup_c::GetRandomId`, the `return -1` line's
column shows its depth). All match both builds.
