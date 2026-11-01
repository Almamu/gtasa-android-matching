# A list walk's latch copied into every path: the advance is in the `while` condition

Family: 4.5

**Symptom:** a loop over a linked list whose body updates a "best so far" pair (`if (better) { pBest = p; best =
x; }`). In the original every path through the body ends in its own copy of the advance and exit test
(`ldr rN, [rN]; cmp rN, #0; bne header`), so the update block is plain code; ours shares one latch, reached through
phi copies or with the update predicated (`itt gt; movgt; vmovgt`) by the if-converter. Ours is shorter (12 to 28
bytes in `RpAnimBlendClumpGetMainAssociation` and `...GetMainPartialAssociation`).

**Try:** the advance in the loop condition, `ListLink *pList = &list; while ((pList = pList->pNext) != NULL)`,
instead of `ListLink *pList = list.pNext; while (pList) { ...; pList = pList->pNext; }`. Check which idiom the
unit's matching functions use first: `RpAnimBlendClump.cpp` uses the condition form everywhere. Block placement
won't make the copies itself (the latch is over `TailDupPlacementThreshold`, `-debug-only=block-placement,
tailduplication` shows it untouched), so they have to exist in the IR. An advance plus `continue` in the skip path
also gives the copies, but needs more source lines.

The line table doesn't tell the two idioms apart: in the original the advance's loads have no line (`0:col`), in ours
they carry the condition's line and column, and that difference is there in already-matching functions of the same
file (`RpAnimBlendClumpGetNumAssociations`).
