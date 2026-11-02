# An inlined helper's loop that starts one index early (a self-compare) changes its caller's schedule

Family: 4.11

**Symptom:** A helper matches out of line, but inlined into a big switch its caller's code differs by a post-RA
scheduling detail nearby (a GOT address's `add r0, pc` two instructions later), and the line table has a line-0 row
on a reload where the original continues the helper's line (a location-list label: ours has an extra range). The
original's DWARF for the helper's locals differs: its result local is a single `DW_AT_const_value` (ours a location
list with more constants), its loop counter's constants are one lower, `DW_OP_consts` where ours has `DW_OP_constu`.

**Try:** Make the locals' constants agree: start the loop at the index the DWARF's counter gives, even if the first
iteration compares an element with itself (`MinListenTime = List[1]; for (int i = 1; ...)`: LLVM folds the first
iteration away, so the out-of-line code doesn't change, but the inlined IR does). `DW_OP_consts` for a constant
`DBG_VALUE` means the local's type is a plain signed base type: LLVM 5 doesn't look through typedefs there, so an
`Int32` counter gives `DW_OP_constu` (no code change). `tools/dwcmp.py --loclists` compares the function's own locals
only; for an inlined helper's, run it on the helper's out-of-line copy. `CStats::ConstructStatLine`'s case 327
(FindLeastFavoriteRadioStation, Stats.cpp).
