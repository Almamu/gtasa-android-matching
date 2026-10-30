# Two accumulators of an inlined loop get each other's registers

Family: 4.9

**Symptom:** a caller's locals that an inlined function accumulates into through pointers (`WorldFindSize(world,
&numPolygons, &numVertices, ...)`) come out with two of their registers swapped (`add lr, r6` / `add r1, r0` the
other way round), whatever the order of the callee's initialisations, increments or the caller's declarations.

**Try:** the order the caller reads them after the call, together with their declaration order. The DWARF lists
the caller's locals in the order of their first `DBG_VALUE` (`tools/locals.py`), which for these is the load after
the call: in `RpWorldStreamWrite` it says `numVertices, numPolygons`, so `w.numVertices = numVertices;` comes before
`w.numPolygons = numPolygons;`, and with `RwInt32 numPolygons, numVertices;` the function matched (of the 48
combinations of store order and declaration order, 3 match, and only this one gives the original's local order). To
find what's wanted first, permute the loop header's phis in the `-S -emit-llvm` output (rename the numbered values,
compile the `.ll` with `tools/cc.sh --c`): one order of the six matched, which narrowed it to the accumulators.
