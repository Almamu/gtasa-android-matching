# A member reloaded after a switch: its merge wasn't threaded before GVN

Family: 4.2

**Symptom:** the original reloads a member (`ldr r0, [sp, #N]; ldr r0, [r0]` through its spilled address) in a test
that one `switch` case jumps straight to (`case 2:` -> `if (bPickUpPeds && !m_pWinchCarriedObject)`), where ours reuses
an earlier load of it; registers differ all over the function as a consequence. `-debug-only=jump-threading` on ours
shows the first JumpThreading pass threading the merge after the switch (or after the block that follows it) at cost
0, so GVN finds the load fully available along the case's path and forwards it. In the original that merge was only
threaded by the second JumpThreading, after GVN: the load still had the following block's exits (calls that clobber
the member) as unavailable predecessors, and GVN's load PRE gives up with more than one.

**Try:** something in the merge block that costs more than JumpThreading's threshold (6 instructions; calls 4,
intrinsics 2) while the first pass runs and is gone by the InstCombine right after it: a dead statement whose
expression tree EarlyCSE only trims at the root (`EndOfRopeSpeed = aSpeeds[31] * CTimer::GetTimeStep();` leaves three
GEPs, three loads and a load of the time step). Any such statement gives the same object, so the shape is a guess
unless something pins it (a FAKEMATCH: `CRope::Update`, #1150); check where it goes by the reloads it gives (after the
switch vs after the next block thread different merges). A compiler barrier there reloads too but keeps the clobber.
