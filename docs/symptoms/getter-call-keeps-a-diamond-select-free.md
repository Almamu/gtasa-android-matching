# A field read through an inline getter keeps an ite pair of loads

Family: 4.4

**Symptom:** `if (A && B) x = local.member.z; else x = 5001.0f;` comes out in the original as a branch on B's
call result if-converted late (`cmp r0, #1; ite eq; vldreq s18, [sp, #..]; vldrne s18, =5001`), ours as a select
(`vldr`, `cmp r0, #0; it ne; vmovne`).

**Try:** read the field through the class's inline getter: `x = local.GetPosition().z;` (`CColPoint`). The
pre-inline SimplifyCFG folds the diamond into a select when the then block is a GEP and a load of a local (safe to
speculate), but not when it's a call; by the time the getter is inlined, the else block has two predecessors (the
`&&`'s two false edges), so only `SpeculativelyExecuteBB` applies, and it takes one instruction (GEP + load is two).
The line table can't tell them apart when the getter call and the member have the same length (`GetPosition()` and
`m_vecPosition`, 13 characters: the `.z` column is the same); an inlined getter that leaves no instructions has no
inlined-subroutine entry. In `CPedStuckChecker::TestPedStuck` (`PedIntelligence.cpp`).
