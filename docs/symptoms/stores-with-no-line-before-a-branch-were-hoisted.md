# Stores with no line of their own before a branch were hoisted from both arms

Family: 4.11

**Symptom:** A function's size matches, but a run of stores comes in another order or another register holds the
base, and in the original those stores have no row of their own: they sit under the previous row (an inline's
header line), and the `if` they precede comes after them. Ours has the assignments' lines.

**Try:** The assignments are in both arms of the `if`. SimplifyCFG hoists what the two arms start with, and
`DILocation::getMergedLocation` drops the location of copies on different lines; an inlined load keeps its header
line, since both copies have the same one. So write the block twice, in the order the sibling arms use.
`NewTileRendererCB` (#1854): the eight `gColourTop`/`gColourBottom` assignments before `if (y == 1)` went into both arms.
The same holds for the end of the arms: a store with no line of its own after a join was sunk (`average = ...` and
`m_fSmoothedValues[t] = average` in both arms of `CLoadMonitor::EndFrame`'s `if (m_iMaxCycles[t])`; with the store
inside the arm, the inner `if` keeps a two-entry join and if-converts to `fminnm`).
