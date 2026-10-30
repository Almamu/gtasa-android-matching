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

**Also:** `tools/locals.py` lists an inlined function's locals by name only (no types or lines) and leaves out those
with no location at all: `llvm-dwarfdump --name=_ZL15WorldSyncCameraP7RpWorldP8RwCamera --show-children` prints the
abstract subprogram with every local and its line. `WorldCameraSync` (baworobj.cpp) went from a register-allocation
mismatch to matching once its inlined `WorldSyncCamera` used the locals listed there (`vViewPoint`, `plpPlanes`,
`goBackToFront`, a `const RwBool isAtomic`, `outside`, `worldSector`, `base`, `viewPointIsHigher`) instead of the
earlier draft's.
