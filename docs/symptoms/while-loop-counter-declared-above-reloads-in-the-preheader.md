# Arguments reloaded in a separate loop preheader: a while loop with its counter declared above

Family: 4.5

**Symptom:** a short walk over a list behind an `if (list)` test. The original reloads the spilled arguments twice:
once for the guard (`ldr r0, [sp, #x]; ldrb r0, [r0]; cbz`) and again in a block of its own before the loop
(`ldrd r6, r5, [sp, #x]`), with the loop's registers swapped against ours; ours loads them once and keeps them in
registers (4 bytes shorter), and the spill slots of the arguments come out in another order for the whole function.

**Try:** the loop's form. In `CAnimManager::LoadAnimFile` (`src/Code/Animation/AnimManager.cpp`) the condition's
column (10 at depth 3: `while(`, where a `for (int32 i = 0; ...` puts it far to the right) and the counter's
DWARF entry (declared one line above the loop, `DW_AT_const_value 0`) gave `int32 i = 0;` then
`while (pLoadUncompressed[i][0] != '\0') { ...; i++; }`. That form keeps the loop's preheader as a block of its own
(the phi copies land there, so the reloads do too) and fixed the spill-slot order of the arguments and every register
swap of the path at once. `i++` folded into the condition (`pLoadUncompressed[i++]`) costs 4 bytes.
