# A shift-down loop that copies the same element every time

Family: 4.5

**Symptom:** a loop that should move array entries down by one (`for (i = j; i < n - 1; i++) a[i] = a[i + 1];`)
comes out in the original with the source and destination addresses computed once before the loop: the body loads
and stores the same two elements on every pass, and only the counter advances. Ours hoists other addresses instead
and is a few bytes off.

**Try:** the original indexes the copy with the outer loop's variable, not the inner one (a bug in the game, which
the PC port must keep): `NodeSwitches[OldSwitch] = NodeSwitches[OldSwitch + 1];` inside the `ClearSwitch` loop made
`CPathFind::SwitchRoadsOffInArea` match. Before calling such a difference "address hoisting", check which registers
each iteration's load and store actually advance.
