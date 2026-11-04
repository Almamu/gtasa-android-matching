# arm64: one store left alone in a run of equal constant stores is a chained assignment's outer member

Family: 4.3

**Symptom:** arm64 only: three members set to one constant come out as `stur x8, [x21, #4]` (the second and third
merged) then `str w9, [x21]`, where ours merges the first two (`str x8, [x21]`, `str w9, [x21, #8]`). The line table
gives each store its own line, in member order, with the columns of an `=` (108:36, 109:38, 110:37 for `.red`,
`.green`, `.blue`), so three statements look right.

**Why:** a chained assignment `a.red = a.green = a.blue = 1.0f;` stores the innermost member first; written over three
lines, each store keeps its own `=`'s line and column. The DAG's store merging then pairs the two stores it meets
first (blue, green), not the lowest offsets.

**Try:** the chained assignment over three lines. `SetLightsWithTimeOfDayColour` (lights.cpp, the lightning flash)
matched on both builds this way. An IR permutation search over the six stores found only orders with green before
red, which is what pointed to it.
