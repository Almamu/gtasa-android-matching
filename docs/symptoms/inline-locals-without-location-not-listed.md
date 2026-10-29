# An inline function's locals that have no location aren't listed

Family: 4.11

**Symptom:** `tools/locals.py` shows an inlined function's locals without types or lines, or not at all: a `CVector Diff`
that was only ever a temporary (optimised into registers, no location in any inlined copy) is missing from the list,
so the source written from it has no such local, and the shape (an assignment through a named temporary) is guessed.

**Try:** Read the function's abstract subprogram in the unit's own DWARF (the `DW_TAG_subprogram` with
`DW_AT_specification` naming it and `DW_AT_inline`, from `llvm-dwarfdump --debug-info` over the unit's compile unit):
it lists every local with its type and declaration line, located or not. `CWorld::FindObjectsInRangeSectorList` and
its siblings (World.cpp) declare `float Distance; CVector Diff;` before the loop, and `Diff = Coors -
pEntity->GetPosition();` then `Distance = Dist2D ? Diff.Magnitude2DSqr() : Diff.MagnitudeSqr()` matched first time.
