# An argument left unset at a call

Family: 4.4

**Symptom:** The original passes fewer registers than the callee takes. For a fifth argument, `[sp]` is never
stored before the `bl`. The caller doesn't even keep that parameter. Ours passes it, and saves the register for it.

**Try:** Define the callee in the same unit. LLVM's dead-argument elimination replaces an argument that the callee
never reads with `undef` at its callers, even for a global function, once it sees the definition. Until then, the
caller can't match.
- `CCollision::CheckPeds` passes `pNearest` to `CheckCameraCollisionPeds`, which ignores its `pNearestDist`. It
  matched as soon as `CheckCameraCollisionPeds` was drafted in `Collision.cpp`.
- `CWaterLevel::RenderHighDetailWaterTriangle` and `RenderHighDetailWaterRectangle` store nothing to the stack
  slots of `PolysNeeded` and `VerticesNeeded` when they call their `_OneLayer` functions, though they compute both
  for a size check. `RenderHighDetailWaterRectangle` matched unchanged once its `_OneLayer` was drafted, even
  though the draft itself doesn't match yet: the callee only has to be defined in the unit.
- Don't drop the argument from the call: the source passes it.

**Also:** a local whose address goes to a callee in the same unit can stay in a register after later calls. LLVM
infers `nocapture` for the parameter once it sees the callee's definition.
- **Symptom:** the original keeps the local in a register (`vstr s16, [r]` straight from the register). Ours reloads it
  from the stack after an external call.
- **Where:** `CCollision::ProcessLineOfSight` passes `&fRatio` to `ProcessLineSphere`, `ProcessLineBox` and
  `ProcessLineTriangle`. It matched once all three were drafted.
- **More examples:**
  - `SphereVsEntity` matched once `TestSphereTriangle` was drafted, because it never reads its plane argument.
  - `BuildCacheOfCameraCollision` only keeps its stores to the static `gbTryDoubleSidedCollision` once a reader
    (`SphereCastVsEntity`) is in the unit.
  - `CWaterLevel::RenderFlatWaterRectangle_OneLayer` loads the file-static `AlphaMain` where ours used its initial
    value (160) as a constant: only `RenderWater`, not drafted then, writes it.
