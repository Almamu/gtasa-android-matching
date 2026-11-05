# Getters after an `||` keep two bit tests apart

Family: 4.8

**Symptom:** a condition on several bit-fields of one word (`bIsStanding && !bWasStanding && (bKnockedUp ||
bKnockedOff)`): ours tests the two standing bits together (`and x9, x8, #3; eor x9, x9, #1; cbnz`), the original
branches on each (`tbnz w8, #1`, `tbz w8, #0`) and ORs the other two as values (`ubfx`, `cset lt`, `orr`). armv7
matches either way.

**Try:** the operand order from the line's columns, with the getters the class has for the bits that stay separate
branches. `CTaskSimpleFall::ProcessFall` (TaskJumpFall.cpp, line 464: columns 11, 47 and 50 are `((pPed`, `||` and its
second operand) matched with `(pPed->m_nPedFlags.bKnockedUpIntoAir || pPed->m_nPedFlags.bKnockedOffBike) &&
pPed->GetIsStanding() && !pPed->GetWasStanding()` (the function's other test already used `GetIsStanding()`); the
same order with the bit-fields read directly still merges the standing tests (InstCombine's masked-compare fold
after SimplifyCFG made one `and` of the three). All 48 orders and getter or bit-field spellings
compile in a minute in parallel.
