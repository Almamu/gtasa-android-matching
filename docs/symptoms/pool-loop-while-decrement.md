**Symptom:** a loop over a pool tests the size with `cmp r0, #1; blt` in ours and `cmp r0, #0; beq` in the original,
which computes `size - 1` first and counts down to -1 (`adds.w r0, r8, #1; bne`).

**Try:** `int32 i = Pool.GetSize(); while (i--) { ... GetSlot(i) ... }` instead of
`for (int32 i = Pool.GetSize() - 1; i >= 0; i--)`. `CFire::ProcessFire`'s vehicle and object pool loops matched
that way.
