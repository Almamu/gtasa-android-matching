**Symptom:** a switch of `return "string";` cases has the original's block layout but its literal pool entries in
another order (each case's `ldr r0, [pc, #...]` offset differs), and the case it preloads before the jump table
differs.

**Try:** the case order in the source, which the layout doesn't show: the pool follows the order the cases were
written in. `ConvertBoneTag2BoneName` matched with the skeleton's order (Head, Neck, Spine1, Spine, Pelvis,
Root, ..., L Breast, R Breast, Belly), not the tags' numeric order.

A switch lowered to compares (no jump table) puts its pool the other way round: the last case's entries first.
`CTaskComplexFollowLeaderInFormation::CreateNextSubTask` matched once `TASK_COMPLEX_LEAVE_CAR` came before
`TASK_SIMPLE_PAUSE` in the source.

The case order also decides the order of a small compare chain (reversed: `emu_glGetFloatv` compares
`GL_MODELVIEW_MATRIX` first because it's the last case) and which return blocks get tail-merged
(`emu_glIsEnabled`). With 5–7 case groups, trying every order is quicker than reasoning: write one file per
permutation of the case groups and run `tools/funcdiff.py -f` on each in parallel (5040 orders take about a minute).
`EmuRenderState.cpp`'s four functions and `GetMaterialParameter` (`EmuLighting.cpp`) matched this way.
