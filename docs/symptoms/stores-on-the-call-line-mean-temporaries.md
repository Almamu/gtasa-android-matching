# Stores of a call's vector arguments carry the call's line

Family: 4.9

**Symptom:** the DWARF names two `CVector` locals declared from other vectors, but in the line table their loads
carry the declarations' lines and the stores (an `ldrd`/`ldrd`, then two `stm`) carry the line of the call they're
passed to; ours stores them with `strd`/`str` at the declarations, and is 4 bytes longer.

**Try:** declare the locals as plain copies and build the arguments in the call from their fields:
`CVector startPos = vStart; CVector endPos = vEnd;` then
`CWorld::GetIsLineOfSightClear(CVector(startPos.x, startPos.y, fHeight), CVector(endPos.x, endPos.y, fHeight), ...)`
(`CPedGeometryAnalyser::IsWanderPathClear`; the `{ }` scope the draft needed for its stack slots went away too).
