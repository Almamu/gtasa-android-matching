**Symptom:** a search over a small array (`bPlaybackGoingOn[C] && pVehicleForPlayback[C] == pCar`, unrolled) is much
longer in the original: each hit sets the index (`mov rX, #i`) and recomputes the array addresses from the GOT,
then branches to one shared body. Ours reuses the addresses of the test and is shorter.

**Try:** find the index first, then act on it outside the loop:
`for (C = 0; C < 16; C++) if (...) break; if (C < 16) { ... }`
(`CVehicleRecording::SkipToEndAndStopPlaybackRecordedCar`, whose `C` is declared at function scope in the DWARF and its
other locals in a block of their own).
