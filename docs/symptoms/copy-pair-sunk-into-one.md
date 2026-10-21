**Symptom:** two branches that copy into the same variable from different sources keep separate copies in the
original (a 12-byte one as `ldm`/`stm`), where ours sinks them into one copy after the branches with a phi of the
source pointer (a spilled pointer and `vldr d16`). Or two branches that copy a matrix (`*pPrtMat = ...`) from
different sources share one copy loop in ours.

**Try:** make the copies differ: copy one field by field (`prtUp.x = renderInfo.dirVec.x; ...`, which the backend
merges into `ldm`/`stm`), or read what the code needs next from each copy's source rather than from the destination
(`prtAt = renderInfo.flatMat.at;` and `prtAt = camMat->at;`). `FxEmitterBP_c::Render` and `RenderHeatHaze`.
