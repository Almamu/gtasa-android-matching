# arm64 shows `memcpy(&a[i], &a[i + 1], n)` where ours has `a[i] = a[i + 1]`

Family: 4.3

**Symptom:** armv7 matches; on arm64 a struct copy's two address computations come in the other order: the original
computes the destination (`umaddl x0, ...`) before the source (`umaddl x1, ...`), ours the source first.

**Try:** an explicit `memcpy(dst, src, sizeof(T))`: arguments are evaluated left to right, while a struct assignment
evaluates its right-hand side first. The line table names it: the copy's call row and the destination on one line,
the source (`i + 1`) on the next. `PipelineNodeDestroy` (#1750).
