# `mvn x` for a negative index: pointer arithmetic, not `[-1 - i]`

Family: 4.7

**Symptom:** arm64 only: an inlined accessor returns the `i`-th element counted backwards from a pointer, inside a loop
over `i`; the original computes the offset with one `mvn x11, x10` on the 64-bit counter, ours with `lsl #32`,
`eor`, `asr #32` (the 32-bit `-1 - i` sign-extended). armv7 matches either way.

**Try:** pointer arithmetic, `*(p - (i + 1))`: each step is sign-extended on its own and folds into a 64-bit `~i`, where
`p[-1 - i]` becomes an `xor` that has lost its `nsw` and has to be sign-extended. `CCollisionData::
GetColModelSection` (ColModel.h) fixed `CCollision::SphereVsEntity` and brought `SphereCastVsEntity` and
`ProcessColModels` to the original's size; its other users (Shadows, PC_PlantsMgr) are unchanged on both builds.
