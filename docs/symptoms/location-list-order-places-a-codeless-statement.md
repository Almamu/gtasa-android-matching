# A location list's order places a statement that left no rows

Family: 4.11

**Symptom:** a local's location list has the right values in the wrong order (the original's `=4 r4`, ours `r4 =4`),
or a constant range is missing. The statement that sets the constant left no rows in the line table: it was
speculated, hoisted or folded into a later instruction. Moving it among statements that do have rows changes no code.

**Try:** move the statement past the calls and inlined code around it. A `dbg.value` stays where its statement was,
and calls and stores don't move across it, so its order relative to them shows in the location list. In
`CBike::PreRender` (#1046), `nWheelParticleFlags = 0; if (i == 0 && flag == true) nWheelParticleFlags |= 4;` gives the
original's `=4` then `r4` only when written before `fTyreTouchSide`'s `GetColModel()` call (line 4078, in the free
lines after the `nUseWheelLine` choice). Written after the wheel position (lines 4079-4084), the list is `r4 =4`, with
the same bytes.
