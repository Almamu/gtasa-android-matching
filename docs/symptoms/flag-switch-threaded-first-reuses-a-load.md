# A flag switch threaded early reuses a load the original repeats

Family: 4.1

**Symptom:** a `switch` only sets local flags, and later `if (flag && !m_pMember)` tests follow it. The original
reloads `m_pMember` in those tests (the arm64 build too, so it's the IR); ours reuses a value loaded before the
switch. `-debug-only=jump-threading,gvn` shows why: the first JumpThreading threads the first `if (flag)` after the
switch (cost 0), which makes the other flags constants on the paths through that block, so it then threads those
paths past the later tests. A test reached by one case only has its load fully available, and GVN removes it or
PREs it.

**Try:** whatever makes the first `if (flag)` block after the switch cost 7 or more for JumpThreading. Then nothing
after it is threaded before GVN, GVN gives up on the loads, and the second JumpThreading threads the same edges. A
dead statement there does it (EarlyCSE keeps the loads of `EndOfRopeSpeed = aSpeeds[31] *
CTimer::GetTimeStep();`, InstCombine deletes them after JumpThreading), but nothing in the line table backs one.
`CRope::Update` (#1203) still lacks the real code. That block's cost is the only thing that matters: every case
order then gives the same object.
