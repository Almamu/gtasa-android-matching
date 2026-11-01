# A local assigned in some paths of a loop body: zeros in the original, a loop-carried spill in ours

Family: 4.9

**Symptom:** a function-scope local (`int16 ArrowPosition = 0` before the loop) assigned only in some paths of the
body. Ours keeps it loop-carried: `movs r1, #0; str r1, [sp, #X]` in the preheader, a reload in the header and spills
around the body. The original has no such slot: the paths that don't assign it set the register to zero before a
join (`movs r4, #0`), and the DWARF's location list for it starts at `const 0` and runs into the first iteration.

**Try:** reset it at the top of each iteration, next to the other per-iteration resets (`pMainString = NULL;
pExtraString = NULL; ArrowPosition = 0;` in `CMenuManager::DrawStandardMenus`, which then matched entirely). It is a
logic fix as well: without it a stale value from an earlier option survives into the `if (ArrowPosition == 0)` test.
