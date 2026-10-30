# Conditional member load picked by a select of addresses

Family: 4.9

**Symptom:** the original picks one of two fields of the same object before a call with a select of their
*addresses* (`adds r2, r1, #4; cmp r0, #0; it eq; addeq r2, r1, #0x14; ldr r4, [r2]`), then calls `new`; ours loads
the fields after the allocation, or selects the loaded values.

**Try:** an `if`/`else` assigning a local before the call (`int iSequence; if (m_bIsLeader) iSequence =
m_pCurrentPair->m_iWaitingTask1; else iSequence = m_pCurrentPair->m_iWaitingTask2; return new
CTaskComplexUseSequence(iSequence);`): SimplifyCFG hoists the two loads into one through a select of their addresses.
A `?:` in the argument, or a local initialised with `?:` either way round, didn't match
(`CTaskComplexAttractorPartnerWait::CreateFirstSubTask`, `CTaskComplexUseAttractorPartner::CreateFirstSubTask`).
