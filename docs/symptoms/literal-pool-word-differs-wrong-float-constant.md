# Same size, the only difference in the literal pool: a wrong float constant

Family: 4.6

**Symptom:** once a function's size and layout match, funcdiff's first difference is past the last instruction, in
a `.word` of the literal pool (`tools/idiff.py` shows no differing instructions), or a `vldr` whose annotated
constant differs between the two columns.

**Try:** read the original's constants with `tools/anno.py` (it prints each `vldr`'s value) and fix the source: it's
a logic bug, not a layout question. `CAERadioTrackManager::TrackRadioStation` clamps the elapsed time with
`CMaths::Max(..., 7000.0f)` and the intro's play time with `CMaths::Min(..., 5000.0f)`; the draft had `0.0f` and
`7000.0f`, which only showed up as pool words once the block placement matched.
