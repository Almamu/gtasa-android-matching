# An argument left unset at a call

Family: 4.4

**Symptom:** The original passes fewer registers than the callee takes. For a fifth argument, `[sp]` is never
stored before the `bl`. The caller doesn't even keep that parameter. Ours passes it, and saves the register for it.

**Try:** Define the callee in the same unit. LLVM's dead-argument elimination replaces an argument that the callee
never reads with `undef` at its callers, even for a global function, once it sees the definition. Until then, the
caller can't match.
- `CCollision::CheckPeds` passes `pNearest` to `CheckCameraCollisionPeds`, which ignores its `pNearestDist`. It
  matched as soon as `CheckCameraCollisionPeds` was drafted in `Collision.cpp`.
- Don't drop the argument from the call: the source passes it.
