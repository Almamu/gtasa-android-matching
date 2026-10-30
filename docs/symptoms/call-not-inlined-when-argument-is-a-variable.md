# Call not inlined when its argument is a variable

Family: 4.4

**Symptom:** the same call with the same arguments is inlined in one caller and called in another (here
`StartRadio(RS_OFF, ...)`: inlined into CheckForStationRetuneDuringPause, a `blx` after `movs r1, #13` in
CheckForStationRetune), and ours inlines both.

**Try:** pass the variable the branch tested instead of the constant (`StartRadio(Station, ...)` inside
`if (Station == RS_OFF)`): the inliner sees no constant argument and gets no bonus for it, and GVN only writes the
constant in later (CheckForStationRetune in AERadioTrackManager). The opposite case is
`constant-argument-defers-inner-inlining.md`.
