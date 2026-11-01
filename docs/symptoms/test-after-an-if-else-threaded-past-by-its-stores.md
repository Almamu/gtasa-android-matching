# A test after an if/else that its branches' stores decide

Family: 4.2

**Symptom:** in the original, both branches of an if/else jump to one shared store (`movs r1, #0` / `movs r1, #4`,
then a single `str`) and on past a later test, while ours tests again, or has a `select` (`it eq; moveq`) where the
original branches (`beq` to a `movs r1, #4`).

**Try:** move the test out of the else branch to after the if/else. In `CPedIntelligence::ProcessStaticCounter` the
`m_iNumFramesWithoutCollision > ms_iNumCollisionFramesTolerance` test sits after `if (GetDamageEntity()) {...} else
{ counter++; if (counter == 0xffffffff) counter = tolerance; }` (its condition's column is the damage test's, not the
increment's): JumpThreading knows the counter is 0 or the tolerance on those paths and sends them past the test, and
the wrap store stays a branch. Also, a tail whose instructions all have line 0 in the original (here the counter
increment and `m_iStaticCounter = 0` at the end) is two source copies merged by SimplifyCFG: write both (one per
`else`).
