# Parameter copy passed on instead of the parameter

Family: 4.9

**Symptom:** same instructions, but a by-value `CVector` parameter is moved from r0-r2 into callee-saved registers
early on where the original keeps it in r0-r2 until it copies it to a local (`stm r3!, {r0, r1, r2}`). Later the
original reloads x and y from the local's stack slot (`ldrd r1, r2, [sp, #...]`) for a call, and stores one member
into that slot (`str r3, [sp, #...]`) at a line of its own.

**Try:** pass the local, not the parameter, after changing the member in the local: the local was passed by
reference to an earlier call, so its members are reloaded from memory and the parameter's registers die at the copy.
`CCreepingFire::TryToStartFireAtCoors`: `TestCoors.z = TestColPoint.GetPosition().z;` then
`StartFire(TestCoors, ...)`, where the draft changed `NewFireCoors.z` and passed `NewFireCoors` (the store's column,
`TestCoors.z =` at depth 4, and the call argument's column point to it).
