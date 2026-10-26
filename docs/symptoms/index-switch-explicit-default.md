**Symptom:** an inlined switch that picks an index (`switch (y) { case -1: index = 5; ... }`) is a lookup table in
the original (`adds r0, r2, #1; cmp r0, #3; bhs; adr r2, ...; ldr.w r0, [r2, r0, lsl #2]`) but a pair of selects in
ours, when one case's value equals the default (`index = 0` before the switch).

**Try:** write `default: index = 0; break;` in each switch instead of only initialising the variable: the case
whose value matches the default then stays a case and the table is built. `CFollowLeaderOffSets::GetOffSet(x, y)`
(inlined in `CTaskComplexFollowLeaderInFormation`'s constructor) matched so; returning from each case also does.

The same in a switch that returns: `d3dToRQ` (texcreate.cpp) keeps its `case A8R8G8B8: case X8R8G8B8: return
TF_RGBA_8888;` as a separate range test (`sub r2, r0, #0x15; cmp r2, #2`) beside the default's `return
TF_RGBA_8888` only when that case is written after the DXT1/3/5 cases; written first, or as an if-chain, the case is
dropped and the function is 30 bytes short.
