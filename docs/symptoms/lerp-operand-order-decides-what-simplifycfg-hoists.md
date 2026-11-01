# Smoothing in both arms of an if: the operand order decides what SimplifyCFG hoists

Family: 4.6

**Symptom:** both arms of an `if` smooth one member towards a target with a different factor
(`CPlane::ProcessControlInputs`' yaw, `== 539` or not); the original loads the member and `CTimer::ms_fTimeStep`
before the branch and keeps the `vsub` in each arm, ours also hoists the `vsub` (SimplifyCFG's
HoistThenElseCodeToIf takes the arms' identical leading instructions, so it stops at the first one that differs).

**Try:** evaluate the factor before the difference: `m = m + (CTimer::GetTimeStep() * k) * (target - m);` instead of
`m += (target - m) * (CTimer::GetTimeStep() * k);`. The arms then start with load, load, `fmul ts, k` (k differs),
so only the loads are hoisted. A single column for the whole right-hand side (the store's is 2 less) points to a
macro there.
