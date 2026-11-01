# A `&&` folded in the other order: the original reads the global through its getter in each test

Family: 4.2

**Symptom:** a test like `pos + speed * t > max && speed > 0.0f` comes out with the speed test first in ours (`vcmpe
speed, #0; ble` then the position test), while the original computes the position first and if-converts the second
test into it (`vcmpe pos, max; itt gt; vcmpegt speed, #0`). Operand swaps, `else`-less ifs and `GetPosition()` for
`GetMatrix()` don't change it. Ours reads the time step from a local (`float fTimeStep = CTimer::GetTimeStep();`).

**Try:** count the columns: when the token after the `*` is 21 characters long where the local's name is 9 (the
compare and the global's load sit 12 columns further right than the local allows), the original calls
`CTimer::GetTimeStep()` again in each test (`m_vecMoveSpeed.x * CTimer::GetTimeStep()`); the loads merge later, but
the IR the and-fold sees differs. `CPhysical::ApplySpeed` (-16 bytes) matched, and with it `ProcessCollision`, whose
tail call's offset depended on `ApplySpeed`'s size.
