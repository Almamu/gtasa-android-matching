# A for loop's increment written as a statement after the load

Family: 4.5

**Symptom:** the original increments the index right after loading the element (`ldr.w r4, [r6, r5, lsl #2]; adds
r5, #1; cbz r4, latch`), with the latch (`cmp r5, fp; blt top`) duplicated after the tests that skip the body;
ours increments in the latch and tests `cmp r5, #0; beq.w`. The line table puts the `adds` on its own line, one
after the load's.

**Try:** `for (i = 0; i < n;) { CEntity *pEntity = ppEntities[i]; i++; ... }` (or a `while`) instead of `i++` in
the `for`. In `CPedAcquaintanceScanner::FindClosestAcquaintance` (`PedIntelligence.cpp`, line 1832).
