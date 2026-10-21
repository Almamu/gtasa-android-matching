**Symptom:** before a call, the original loads a pointer argument back from an object's member (`ldr r1, [sp,
#0xd8]`) where ours passes a local's address (`add r1, sp, #...`), or the other way round.

**Try:** pass it the way the original reads it: through the member or its getter. `CBmx::PreRender` attaches a
local `RwMatrix` to a `CMatrix` (`tempMat.m_pRwMat = &tempRwMat`) and then calls
`tempQuat.Get(tempMat.GetRwMatrix())`, not `tempQuat.Get(&tempRwMat)`.
