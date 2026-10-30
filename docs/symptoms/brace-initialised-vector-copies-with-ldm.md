# A vector copied with ldm where ours uses vldr d16

Family: 4.9

**Symptom:** the original copies three floats with `ldm r5, {r1, r2, r5}` (then `stm` or separate stores); ours loads
`vldr d16` plus an `ldr`, which is how a 12-byte struct copy (a memcpy) is lowered.

**Try:** three separate float copies, which the load/store optimiser merges into `ldm`/`stm`: a brace initialiser,
`RwV3d vel = {m_pObjectInfo->m_breakVelX, m_pObjectInfo->m_breakVelY, m_pObjectInfo->m_breakVelZ};` instead of
`*(RwV3d *)&m_pObjectInfo->m_breakVelX` (`CObject::ObjectFireDamage`, `CObject::ObjectDamage`; the columns show `{`
and the member names), or field-by-field stores `pMatr->xy = Forward.x; ...` instead of `pMatr->GetForward() =
Forward` (`CObject::SetMatrixForTrainCrossing`: `ldm`/`stm` under one line, the columns those of `Forward.x`).
