# Unused locals the DWARF puts at function scope are statics, and their allocas reorder phis

Family: 4.11

**Symptom:** loops' variables come out in swapped registers (and, through Reassociate's ranks, an `a && b` after the
loop tests its terms the other way round), whatever the condition's spelling; `tools/m2rorder.py --search` only
finds "add N allocas" changes. The DWARF lists some unused locals at the function's own scope with no location, but
with declaration lines inside a nested block (`R2`/`G2`/`B2` in `CFireManager::Update`, lines 371-373 in the group
loop's shadow block).

**Try:** declare them as function-local statics where they are, `static UInt8 R2;` (LLVM 5 emits a block-scope
static at the subprogram, and an unused one has no location), as for the constants of §4.11's function-local static
row. Plain locals leave dead allocas in SROA's list, which changes the order mem2reg processes the others and so the
loops' phi order; a static has none. `CFireManager::Update` matched this way.
