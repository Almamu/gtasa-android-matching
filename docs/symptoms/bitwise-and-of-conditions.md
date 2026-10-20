**Symptom:** several cheap comparisons are all computed into registers before a branch on an unrelated condition, then
combined with `and`s and tested once (`ands r1, r2; ands r1, r3; cmp r1, #1; bne`); ours branches on each, or
combines them with inverted `orr`s after the branch.

**Try:** bitwise `&` between the comparisons, `a && (x < 0.9) & (y == 4) & flag`
(`CCustomCarEnvMapPipeline::CustomPipeRenderCB`, in `wip/`): with `&&` clang merges the blocks differently.
