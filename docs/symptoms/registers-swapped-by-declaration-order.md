# Two loop values in each other's registers

Family: 4.9

**Symptom:** a same-size function with a loop counter and an accumulator (or two counters) in each other's
registers, sometimes with the zeroing `mov`s in another order before the loop.

**Try:** reorder the names in the declaration (the DWARF lists the locals by first value, so the order on a shared
declaration line isn't recorded): `Int32 TotalAdjacentNodes, Node, C, CurrentAdjacentNode;` matched
`CPathFind::CompleteNewInterior` and `Int32 Region, Index;` matched `FindParkingNodeInArea`. mem2reg creates the
loop phis in declaration order, and the register allocator follows it.
