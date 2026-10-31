# Stores tail-merged across if/else-if blocks: the order the inlined call's line gives

Family: 4.3

**Symptom:** several `if`/`else if` blocks end with the same stores (a flag, a time, another flag), which the
original merges into one shared tail (on line 0) and ours only partly, a few bytes bigger.

**Try:** the store order inside each block; the merged tail's order doesn't tell it, but an inlined getter's line
does. In `CAERadioTrackManager::CheckForStationRetune` `CTimer::GetTimeInMilliseconds()` is inlined at the line
right after each block's last own statement (1837, 1847, 1857), so `m_nLastRetuneTimeMs = ...` comes before
`m_bDisplayNewStationName = true;` and `m_bRetuneStartedThisFrame = true;`. Of the six orders, that one matched
(532 bytes).
