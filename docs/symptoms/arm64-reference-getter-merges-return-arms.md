# A reference getter lets two returns share one load

Family: 4.4

**Symptom:** on arm64, a function returning one of two objects' members (`if (a && b) return x->m_v; return
y->m_v;`) loads each arm's vector separately and merges three addresses or values (`add x8, x11, #0x68` ... three
times per arm, then `ldr`s), where the original picks the object with a `csel` and loads once (`cmp x9, #0; csel x8,
x8, x9, eq; ldp s1, s2, [x8, #0x6c]`). armv7 matches either way.

**Try:** the class's inline reference getter instead of the member (`return pPed->m_pMyVehicle->GetMoveSpeed();`):
the two loads go through the same getter's GEP, so SimplifyCFG sinks them into one load from a selected base.
`CPlayerInfo::GetSpeed` matched (its DWARF has no inlined `GetMoveSpeed`: a getter that leaves no instructions
leaves no record). The opposite also happens: `FindObjectToSteal` matched with `pPed->m_pMat->GetForward()` where
the draft's `pPed->GetMatrix()` added an inlined call the original lacks (`tools/dwcmp.py`'s `calls-extra`).
