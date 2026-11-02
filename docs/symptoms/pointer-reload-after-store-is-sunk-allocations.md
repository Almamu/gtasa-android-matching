# A pointer reloaded right after it was stored: two sunk allocations

Family: 4.4

**Symptom:** the original stores a `new[]` result into a member, writes through it, then loads the member again
(`str.w r0, [r1, #0x8e4]; vstr s0, [r0]; ldr.w r0, [r1, #0x8e4]`) where ours reuses the register and is 4 bytes
short. The member store has line 0 in the line table, the `new` call the line of an `else` branch (with a size
computation such as `num * 10` on that line too), and the local holding the size has no location in the DWARF. TBAA
should let GVN forward the pointer, and a volatile read was the only way to force the reload.

**Try:** the allocation written in both branches of the `if` that picks the size, each storing to the member
(`if (...) p->m = new float[num * 4 + 1]; else p->m = new float[num * 10 + 1];`). SimplifyCFG sinks the two calls
and the two stores into one: the call keeps the second copy's line, the store gets line 0 (two lines merged), the size
local is never used, and the member is loaded again after the write. `CCamera::LoadPathSplines` (`cutscenecamera.cpp`,
#423).
