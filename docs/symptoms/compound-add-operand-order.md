# Integer `+=` adds its operands the other way round

Family: 4.7

**Symptom:** an add of two loaded fields comes out `adds r3, r5, r4` where the original has `adds r3, r4, r5`;
writing `b + a` instead of `a + b` changes nothing.

**Try:** `a = a + b` instead of `a += b`. Clang loads the right-hand side of a compound assignment first, and
Reassociate ranks loads by load order, so the load order decides the operands. `TimeToLeaveLink = TimeToLeaveLink +
TimeToGetToNextLink;` matched in `CCarCtrl::PickNextNodeRandomly` (the integer twin of the float rows in 4.6).
The same for `-=` with a call on the right: `CTaskTimer::Stop` (`src/Code/Task/TaskTimer.h`) as `m_iDuration -=
GetTimeElapsed();` computes `m_iStartTime - now` first (`subs r0, r1, r0`) and loses every `StopTimer` in
`TaskCar.cpp`; `m_iDuration = m_iDuration - GetTimeElapsed();` gives the original's `duration - now + start`.
