**Symptom:** a switch of `return "string";` cases has the original's block layout but its literal pool entries in
another order (each case's `ldr r0, [pc, #...]` offset differs), and the case it preloads before the jump table
differs.

**Try:** the case order in the source, which the layout doesn't show: the pool follows the order the cases were
written in. `ConvertBoneTag2BoneName` matched with the skeleton's order (Head, Neck, Spine1, Spine, Pelvis,
Root, ..., L Breast, R Breast, Belly), not the tags' numeric order.

A switch lowered to compares (no jump table) puts its pool the other way round: the last case's entries first.
`CTaskComplexFollowLeaderInFormation::CreateNextSubTask` matched once `TASK_COMPLEX_LEAVE_CAR` came before
`TASK_SIMPLE_PAUSE` in the source.

