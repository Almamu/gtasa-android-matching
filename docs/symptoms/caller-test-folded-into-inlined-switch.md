# An inlined switch that stays a jump table with no inlined DIE

Family: 4.1

**Symptom:** an inline function's `switch` (say a type-to-index map) is a `.Lswitch.table` lookup in ours, but in
the original some of its inlined copies are jump tables (`tbh`, `movs r0, #N` per case) that have no
`DW_TAG_inlined_subroutine`: the switch carries the caller's line and column, the case blocks line 0, and one case
value goes somewhere else entirely (past the call that uses the result).

**Try:** the caller tests the same value just before the call: `if (Type != GARAGE_HIDEOUT_SEVENTEEN) { Store(...
[FindSafeHouseIndexForGarageType(Type)]); }`. SimplifyCFG folds the compare into the inlined switch (a new switch at
the `if`'s location, so the inlined scope disappears), and a case that leaves for another block keeps it from
becoming a lookup table. The odd case value in the jump table names the tested constant; the switch's column is
the `if` condition's. `CGarage::Update` (`src/Code/Control/garages.cpp`, lines 2305 and 2344 of the original)
matched this way.
