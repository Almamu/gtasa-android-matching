# A merged pair of byte stores scheduled too early: the second assignment is further down

Family: 4.3

**Symptom:** two adjacent `bool`/byte members cleared together come out as one `strh` (on the first assignment's
line) that the original schedules later than ours, after stores from lines below it.

**Try:** move the second member's assignment further down: the merged store takes the first store's line but the
later store's place. In `CAERadioTrackManager::Reset` the `strh` of `m_bReadyToRetune`/`m_bPlayRadioDuringPause`
(line 754) sits after line 756's store in the original; with `m_bPlayRadioDuringPause = false;` after
`m_nRetuneTimeMs = 0;` it matched (anywhere between there and `m_nScriptRetuneStationID` gives the same code).
