# arm64: a load both branches start with is hoisted when it's the first operand

Family: 4.6

**Symptom.** Two or three branches compute `X + CTimer::GetTimeInMilliseconds() + C`; the original loads the timer
(and a shared constant) once, before the test that picks the branch, and each branch has only its own `fmadd`/`fadd`.
Ours loads the timer in every branch, a few instructions longer; armv7 matches.

**Cause.** SimplifyCFG hoists the identical leading instructions of both successors. With the timer first
(`CTimer::GetTimeInMilliseconds() + pAnim->GetTotalTime() * 1000.0f + 500.0f`), every branch starts with the same
load; with it second, they start with different loads and nothing is hoisted. The columns agree: the `+` after the
timer call is the first operator (`CTaskSimpleBeHitWhileMoving::StartAnim`, lines 4464-4469).

**Fix.** Put the shared operand first in every branch.
