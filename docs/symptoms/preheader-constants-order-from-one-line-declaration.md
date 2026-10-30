# Two constant moves before a loop in the other order (`movs r1, #1; movs r6, #0`)

Family: 4.9

**Symptom:** everything matches except two adjacent constant moves that initialise a loop's phis (`for (C = 1; ...)`
and `CurrentIndex = 0`), swapped. Statement order, phi order in the IR and recompiling edited IR change nothing.

**Try:** the order of the loop counter in its one-line declaration: `CWorldScan::ScanWorld` declared
`Int32 C, C2, C3, NumHullPoints;` and matched with `C` anywhere after `C2` (`Int32 C2, C3, C, NumHullPoints;`).
The DWARF can't tell these apart (same line, and its listing order didn't change), so pick the most natural
order that matches.
