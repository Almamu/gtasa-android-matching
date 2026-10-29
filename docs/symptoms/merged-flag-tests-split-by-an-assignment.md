# Two flag tests merged into one mask test

Family: 4.2

**Symptom:** two bitfield tests of the same word (`if (p && p->bA) { if (!p->bB) ... }`) come out in ours as one
mask test (`and.w r0, r0, #0x2100; teq.w r0, #0x100`), where the original keeps them apart (`tstne.w r0, #0x100`,
then later `lsls r0, r0, #0x12; bmi`) and lays the loop out rotated.

**Try:** a statement between the two tests: assigning a local the inner block uses before the inner `if`
(`CBaseModelInfo *pModelInfo = CModelInfo::GetModelInfo(pEntity->GetModelIndex());` ahead of
`if (!pEntity->m_nFlags.bImBeingRendered)`). The load is sunk into the branch afterwards, but the tests aren't merged.
`CStreaming::RemoveBigBuildings` matched that way.
