**Symptom:** the original loads a local vector's `x`/`y` as one pair (`vld1.32 {d16}` or `vldr d16`) and subtracts
them as a vector, while ours loads and subtracts the components one by one; registers differ around it.

**Try:** check what the later stores read. In `CCoronas::RegisterCorona` the coordinates stored into the corona are
the `Coors` parameter, not the transformed `coronaPos` the range tests use (`ldr.w r0, [r8, #0x8]` with `r8` the
parameter). Once `coronaPos` only fed the comparisons, the vectorised pair load came back.
