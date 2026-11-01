# A redundant null test keeps a reload GVN would remove

Family: 4.9

**Symptom:** after a condition that already loaded a field through a pointer (`m_pClimbEnt->GetIsTypeObject()`,
`...GetIsTypeVehicle()` in an abort test), the original reloads it in the next test (`ldrb; and #7; cmp #2; it eq;
streq` on every path) while ours reuses the earlier value and jump-threads the store; a full memory clobber there
also reloads the pointer itself, which the original doesn't.

**Try:** a null test the pointer can't fail: `else if (m_pClimbEnt && m_pClimbEnt->GetIsTypeVehicle())`
(`CTaskSimpleClimb::ProcessPed`). Jump threading splits the block before GVN, the pointer becomes a phi, GVN's
phi translation of the field's address fails and the load stays; the null test itself is folded later and leaves
nothing. Check it with a temporary `volatile` read of the field first: if that matches, the load just has to survive.
