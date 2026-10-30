# A local vector kept on the stack, read through a selected pointer

Family: 4.9

**Symptom:** the original copies a position into a local `CVector` on the stack (`vstr d16, [sp, #0x20]`, a bigger
frame), then picks a pointer on a test (`add r1, sp, #0x20` on one path, the other entity's matrix position on the
other) and loads `x`/`y` once after the join for a single call. Ours keeps the local in registers, calls the function
on each branch, and has a smaller frame.

**Try:** one call with a `?:` between the two lvalues, so the address of the local flows into a phi:
`ApplyTurnForce(0.0f, 0.0f, f, ((iRand & 1) ? vPedPos : pPed->GetPosition()).x - vVehiclePos.x, ...)`. The DWARF
showing a single inlined call (`ApplyTurnForce(float x6)`) where the source seems to need two is the hint
(`CTaskComplexProstituteSolicit::ControlSubTask`, still not matching for other reasons).
