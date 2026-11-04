# arm64's shared tail shows a loop left through its condition

Family: 4.5

**Symptom:** a loop whose paths all end with the same statement (an append, a counter step) and some of which
return: armv7's original has a separate copy of the tail on the return paths and on the continue paths (rows at
line 0), and a shape-only workaround matches it, but arm64's original has one shared tail followed by a
`cbnz` on the loop variable, with that variable set to 0 (`mov xN, xzr`, no row of its own) on the paths that
leave. armv7's jump threading threads those known-null paths straight to the exit; arm64's keeps the phi.

**Try:** replace the early returns with a null/false assignment to the loop condition's variable and let the
condition end the loop (`while (nextEdge)`, `nextEdge = NULL;` where it returned). `TriStripFollow` (#1068,
bameshop.cpp) gets arm64's layout this way (804 bytes against 812, a register swap left) while armv7 still needs
the workaround: check both builds before settling on either.
