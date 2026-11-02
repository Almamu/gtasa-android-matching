# Load test first lets GVN PRE the reload

Family: 4.2

**Symptom:** After an `if` whose body calls an inline that writes memory (`if (p->Dist != K) RemoveNodeFromList(p);`),
the original reloads the field at the end of that body (`ldrh r1, [r0]`) and, on the other path, reuses the
constant it already knows (`movw r1, #K`), then tests a counter and the field (`cmp r4, #N; bgt; cmp r1, r2; bne`).
Ours tests the counter first and loads the field after it, in its own block; the layout around it, the epilogue's
place and the allocation differ.

**Try:** Put the load's test first in the `&&`: `p->Dist == K && Count < N`, not `Count < N && p->Dist == K`.
SimplifyCFG folds the cheap counter test into an `and` with the load in the join block, so GVN's load PRE fills it
from the edge's known value and a reload in the writing path, and the `and` still comes back counter-first
(`CPathFind::DoPathSearch`, line 1906; the counter-first spelling leaves the load behind a branch, where PRE can't
reach it).
