# GOT address reloaded between two calls means an else

Family: 4.4

**Symptom:** two calls on the same object in consecutive statements (`AudioEngine.StopRadio(...)`,
`AudioEngine.ReportFrontendAudioEvent(...)`) each load the object's address from the GOT again in the original;
ours loads it once and keeps it in a callee-saved register (an extra push), and the registers drift from there.

**Try:** look for a branch that jumps to the second call: the first call was conditional, here
`if (m_ActiveSettings.StationID == RS_OFF) { ...; } else AudioEngine.StopRadio(NULL, true);` followed by the
report. SelectionDAG only shares a GOT load within a block, so a reload is a block boundary
(CheckForStationRetuneDuringPause and CheckForStationRetune in AERadioTrackManager).
