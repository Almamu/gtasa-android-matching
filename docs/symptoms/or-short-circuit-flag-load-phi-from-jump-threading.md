# `A() || B()` on inline flag loads: the first load becomes a phi with an earlier load of the same flag

Family: 4.8

**Symptom:** after a block that tests the same flag on some paths (an inlined `IsCutsceneRunning()`), the original
loads the flag in a small block that only some predecessors enter, and the paths that tested it jump past that
load with the value still in a register (`bne` into the middle of the block, after `ldr r0, [r0]; ldrb r0, [r0]`);
a path that skipped the test keeps its own copy of the earlier load. The combined value is still or-ed without
branches (`orrs; uxtb; cmp; movne`), and the flag store has no row of its own (it takes the next statement's).
Ours, `m_bInCutscene = IsCutsceneRunning() | IsCutsceneProcessing();`, reloads the flag on every path.

**Try:** `||`: `flag = false; if (A() || B()) flag = true;` (or an if/else). The branch on the first load is what
JumpThreading's `SimplifyPartiallyRedundantLoad` looks for (a branch on `icmp (load), C`): it splits the
predecessors that don't have the value into a new block with the load and builds a phi, which GVN's load PRE
can't (one unavailable predecessor at most); SimplifyCFG turns the `||` back into an `or` later. `flag = A() ||
B();` gives the same code but a row for the store. `|` and `||` have the same columns. `CPostEffects::Render`
(2840; `MobileRender` 3254 gives the same bytes either way).
