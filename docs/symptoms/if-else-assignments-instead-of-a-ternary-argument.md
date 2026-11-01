# An if/else of two calls, not a ternary argument: the load after the call

Family: 4.3

**Symptom:** ours loads an argument (`ldr.w r8, [r9, #0x18]`, `m_pRwObject`) before a call that picks another
argument (`CClothes::GetDefaultPlayerMotionGroup()`) and keeps it in a callee-saved register. The original loads it
after the call, into the argument register.

**Cause:** with `Blend(m_pRwObject, Get() == FAT ? A : B, ...)` the arguments are evaluated left to right, and the
load can't move past the call. The original calls `Get()` in an `if` (its own line, 1397) and has two assignments
(`pIdleTired = Blend(m_pRwObject, A, ...)` / `else pIdleTired = Blend(m_pRwObject, B, ...)`), which SimplifyCFG sinks
into one call with a phi of the group (`moveq r1, #0x4c`), loading after `Get()`. Then `pIdleTired->SetFlag(...)` on
its own line (1401, the DWARF's inlined call).

**Try:** when the call's arguments come from two lines in the line table (the selector's line, then the call's a few
lines later), write the if/else of assignments. The call's column (19 = 5 tabs + `pIdleTired = `) gave away the
assignment.
