**Symptom:** four or more stores of the same constant to adjacent members come out as one `vst1.32` of a `q` register
(after a `vmov.i32 q, #0`) in ours, as pairs of `strd` in the original, or the other way round.

**Try:** the members' assignment order. The DAG only merges stores that come together in the source; in
`CAERadioTrackManager::Reset` the original sets `m_nRetuneTimeMs` and `m_nRetuneStationID` several statements after
their neighbours (the line table puts the `strd` of each pair on the first member's line), so `0x50`–`0x5c` become two
`strd` instead of one vector store.
