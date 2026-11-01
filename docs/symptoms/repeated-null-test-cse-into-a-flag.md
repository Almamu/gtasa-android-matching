# A pointer's second null test becomes a flag register

Family: 4.2

**Symptom:** after a join, ours tests a bool kept in a register (`mov.w r10, #1` / `mov.w r10, #0` on the paths in,
then `cmp.w r10, #1` or an `and` with it) where the original tests the pointer itself again (`cmp.w r9, #0; beq`).
The pointer was null-tested before the join as well, in the same spelling (`!p ||` there, `p &&` later): EarlyCSE
merges the two `icmp ne p, null`, and jump threading plus value propagation turn the reused compare into a phi of
constants.

**Try:** spell the two tests differently, as the columns say: `CTaskSimpleInAir::ProcessPed` matched with
`if(pParent==NULL || !pParent->IsClimbDisabled())` (the `||` at 1251:20 needs `pParent==NULL`) and `else
if(m_fEdgeHeading < -1000.0f && pParent)` (the pointer test has the `&&`'s column, 1259:38): an `icmp eq` and a
later `icmp ne` aren't CSE'd, so the pointer is tested again.
