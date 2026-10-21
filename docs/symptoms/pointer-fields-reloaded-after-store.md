**Symptom:** after storing the first component of a result through a pointer, the original reloads the inputs
(`vldr` from the source pointers again) and recomputes a difference it already had in a local. Ours reuses the local
and is shorter.

**Try:** compute from the pointers each time instead of the local: `res->y = lineA->y + (lineB->y - lineA->y) * d;`
rather than `res->y = lineA->y + ab.y * d;`. The store through `res` may alias `lineA`/`lineB`, so the original
reloads them (`FindClosestPtOnLine` in `fxInfo.cpp`).
