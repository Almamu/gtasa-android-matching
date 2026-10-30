# Merged stores come out in another order

Family: 4.3

**Symptom:** a run of member stores that the backend merges (four byte stores into one word store, two adjacent
ints into an `strd`) comes out in another order: ours `str` (the merged bytes), `strd`, `str`, the original `strd`,
`str`, `str` (the merged bytes last).

**Try:** reorder the statements and check which orders match: the line table only pins the first store of each
merged group (the merged store takes its line). In `CAEAmbienceTrackManager::Reset` (and the copy of it in
`StopSpecialMissionAmbienceTrack`), with the line table's three stores in place, every order ending with one of the
byte stores matched and every order ending with an int store (`m_nPreviousAmbiencePlayTimeMs = -1`,
`m_nPreviousAmbienceStopTimeMs = 0`) didn't; a script compiling all orders of the free statements found that in a
minute.
