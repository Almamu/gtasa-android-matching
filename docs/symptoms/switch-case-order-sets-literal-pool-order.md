# Literal pool entries in another order: a switch's case order

Family: 4.2

**Symptom:** the same instructions, but two GOT-offset words in the function's literal pool are swapped (the
`ldr rN, [pc, #...]` offsets of two loads differ by 4 each way), for globals that a switch picks between (one
table per case, the switch's result a phi of addresses). A jump table can match while this doesn't, and a size
difference elsewhere hides it.

**Try:** the case order. ISel materialises each phi's constant operand in its predecessor block, in reverse
post-order of the CFG, and the pool takes the order the entries are created in; the switch's successors (default
first, then the case labels in source order) set that DFS order. In `cBuoyancy::ProcessBuoyancyBoat`
(`Floater.cpp`) the original's pool (Dinghy, Speed, Sail, then the default table) came from the order `case 484`
(Sail), `case 472/473` (Dinghy), the Speed cases, `default`; the jump table is the same for every order.
Script it: all 24 orders of the case groups compile in a minute.
