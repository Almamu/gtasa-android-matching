# Loop whose body sits at function depth is a goto

Family: 4.5

**Symptom:** a retry loop comes out a few bytes off, with an odd loop-carried value (the original returns
`r & !flag` from a register carried round the loop uninitialised) that no `while`/`do`/`break`/flag form
reproduces; the line table's columns put the loop's statements at the function's own depth (a `float X =` at one
tab, its `if (` conditions at column 6, `else if (` at 11), so there is no loop statement around them.

**Try:** a label before the recomputed declaration and `goto` back to it from each retry path, with one
`return true;` after the if/else-if chain. `CPopCycle::FindNewPedType` matched (1216 bytes, from 1200) with
`TryAgain: float HighestShortage = ...;` and `goto TryAgain;` in the dealer and gang branches.

The same holds inside a block: bameshop's `TriStripMeshGenerate` (RenderWare, 4-space indents) had its attempts loop
as `while (currentAttempt < 4) { ... if (currentAttempt < 4) continue; ... }` with the original's instructions but an
8-byte smaller frame and other spill slots (3200 bytes against 3184). The columns put the loop body's `for (j = 0;
...)` and `switch (currentAttempt++)` at the else block's own depth (1231:13, 1237:13); a label before the body and
`goto nextAttempt;` in place of the `continue`s gave 3184 bytes and the original's code.
