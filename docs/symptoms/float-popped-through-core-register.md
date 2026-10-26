**Symptom:** a float read from a byte buffer is loaded with `ldr` into a core register and moved to a VFP register
with `vmov` (`ldr r4, [r1, #4]` … `vmov s16, r4`), where ours loads it straight with `vldr`.

**Try:** read it with `memcpy` into the local (`T ret; memcpy(&ret, data, sizeof(T));`) instead of `*(T *)data`.
InstCombine turns the 4-byte `memcpy` into an integer load and a bitcast, so the value arrives in a core register.
The render queue's `RQ_PopFromQueue<T>` reads this way (`RQ_Command_rqSetAlphaTest`).
