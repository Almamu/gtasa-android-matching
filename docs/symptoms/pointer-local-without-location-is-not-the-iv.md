# A loop pointer local with no DWARF location: it isn't the induction variable

Family: 4.5

**Symptom:** a loop over an array of structs where the original's pointer register points at a later field (the
other fields reached with negative offsets) and ours at the struct's start; the pointer local has no location in
the original's DWARF while ours has one, and the original's pointer set-up and increment have no rows of their own
(they sit on the `do` and the loop test's rows).

**Try:** a pointer whose values aren't the addresses used, so loop strength reduction replaces it: start it one
element before the array and advance it at the top of the body (`cl = &packet->clusters[-1]; do { cl++; RESET(cl);
} while (--n);`). `_rxPacketDestroy` (`wip/RWMBR/SDK/src/pipe/p2/p2altmdl.cpp`) matched, with `cl` losing its
location as in the original. The same LSR base choice in `_rxEmbeddedPacketBetweenNodes` (index `n - 1`, no pointer
local in the DWARF) is still open.
