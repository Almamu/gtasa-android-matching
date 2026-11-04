# Direct array indexing where the DWARF lists no inlined accessor

Family: 4.4

**Symptom:** arm64 computes a node pointer with `lsr w`/`umaddl` (a 32-bit index zero-extended) where ours has
`lsr x`/`madd`, or reloads `pNodes[region]` after the region test where the original reuses it; the original's
DWARF lists no inlined `FindNodePointer`/`IsRegionLoaded` at that line (`tools/dwcmp.py` reports them as
`calls-extra`, or a `GetRegion` as `calls-missing`).

**Try:** spell out what the DWARF shows: `&pNodes[Node.GetRegion()][Node.GetIndex()]` and `if (!pNodes[Node.GetRegion()])`
instead of the accessors (`CPathFind::FindNodeOrientationForCarPlacement`, `FindNodePairClosestToCoors`), and the
other way round where the DWARF has the accessor and ours spells it out (`CCarCtrl::FindNodesThisCarIsNearestTo`:
`ThePaths.FindNodePointer(Node2)`). The by-value accessor argument keeps a 64-bit copy of the address that the direct
form doesn't. Both builds match.
