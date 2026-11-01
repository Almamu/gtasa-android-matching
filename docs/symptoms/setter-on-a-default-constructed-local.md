# Setter on a default-constructed local

Family: 4.4

**Symptom:** same code shape but other registers or 4 bytes off, and `tools/dwcmp.py` reports an inlined setter
missing at a line a few below the declarations (`calls-missing: CNodeAddress::SetEmpty line 3776`) and our default
constructor as extra. The constructor already does what the setter does, so the original's constructor store is dead
(DSE drops it, its inline leaves no instructions and isn't in the DWARF) and the setter's store, later, is the one
left: a store at another place in the block, and other registers.

**Try:** declare the local with its default constructor and call the setter where the DWARF says
(`CNodeAddress ClosestNode;` ... `ClosestNode.SetEmpty();` before the region lookups): `CPathFind::FindNodeClosestToCoors`
(pathfind.cpp) matched. Run `tools/dwcmp.py -f` on every near miss first: in the same unit it also showed
`DoPathSearch` computing `pCandidateNode = FindNodePointer(...)` once, before the traffic test (ours called it twice,
-4 bytes), and two locals declared in another order on one line.
