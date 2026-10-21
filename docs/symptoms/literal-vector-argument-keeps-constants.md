**Symptom:** a local vector initialised with constants is used later in arithmetic; the original folds its constant
components (`vmul s2, s4, #0.0`-style constant pool loads, no stack reloads), ours reloads them from the stack after a
call that took the vector by reference.

**Try:** pass a temporary to the call instead of the local: `CrossProduct(CVector(0.0f, 0.0f, 1.0f), m.GetRight())`
and keep `CVector TempUp(0.0f, 0.0f, 1.0f)` only for the arithmetic (`CObject::SetMatrixForTrainCrossing`). Once the
local's address escapes into the call, its stores can't be forwarded past it.
