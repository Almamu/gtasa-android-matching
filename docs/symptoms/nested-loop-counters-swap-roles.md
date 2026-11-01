# Nested loop counters that swap roles between two loop nests

Family: 4.5

**Symptom:** a nested loop over a 2-D array is the original's size, but spill slots or GOT entries in its literal
pool come out in another order (LSR expands the per-array addresses from the inner IV's use list, and that list
differs); the LFTR'd latch compare (whose location LSR's new IV increment takes) sits at a column that the inner
`for` header can't give with the counter the draft uses. `CTimeCycle::Initialise`'s colour-grade loop: 3745:17 with
`for` at column 3, where `for (Weathers = 0; Weathers < 8; ...)` puts `<` at 31.

**Try:** solve the column for the counter's name length (`for (V = 0; V < N; V++)` at column c puts `<` at
c + 2·len(V) + 12) and look for a DWARF local of that length. In `CTimeCycle::Initialise` it's `i`: the colour loop
reads `for (Weathers = 0; Weathers < 23; Weathers++) for (i = 0; i < 8; i++)` with `m_vRedGrade[i][Weathers]`, so the
function's two counters (int `i`, Int16 `Weathers`) swap roles against the TIMECYC loop above it. The same memory
accesses, but the narrow counter is now the outer one, which changes the inner IV's widening and its use list: the
function matches.
