# An and formed after Reassociate keeps the source's operand order

Family: 4.8

**Symptom:** one `and.w` of a bool and a pointer test has its operands swapped (`and.w r6, r4, r0` with the bool's
phi first in the original, `and.w r6, r0, r4` in ours), and no spelling of the test (`&`, `&&`, `?:`, either order)
changes it. The bool's location list in the original is only constants (`=1 =0`), and the line table puts the and
on one line and the branch on its value on another, which tests the bool with a second term.

**Try:** Reassociate sorts an `and`'s operands by rank, and a phi (memory-dependent, ranked by its block) outranks a
compare of a value loaded earlier, so an `and` that exists by Reassociate comes out compare-first. Clear the flag in
its own statement and test it alone: `if (pEnvMatData == NULL) useEnvMap = false;` then
`if (useEnvMap && carLodLerp < 1.0f)`. The pointer test is then a separate branch until the late SimplifyCFG folds
it (after GVN removed the duplicate compare), with the phi first. `CCustomCarEnvMapPipeline::CustomPipeRenderCB`
(#1218): lines 618 (`if(pEnvMatData == NULL)`, column 6) and 623/713 (`useEnvMap` at 7, the `&&` at 17,
`carLodLerp` at 20) fit, and the location list became the original's `=1 =0`.
