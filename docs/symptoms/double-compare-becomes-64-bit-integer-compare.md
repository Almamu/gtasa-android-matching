# A compare cast to double comes out as a 64-bit integer compare

Family: 4.7

**Symptom:** the original compares an unsigned 32-bit value with a signed one as 64-bit integers (`movs r2, #0`,
`subs r0, r0, r1`, `sbcs.w r0, r2, r1, asr #31`, then a signed `ge`/`lt`): the unsigned side zero-extended, the signed
side sign-extended. An `(Int64)` cast on the unsigned side gives the same bytes, but the line table's columns don't
fit it.

**Try:** a `double` compare: `if (((double)CTimer::GetTimeInMilliseconds()) >= (pVehicle->AutoPilot.TimeToLeaveLink +
pVehicle->AutoPilot.TimeToGetToNextLink))`. Both conversions to double are exact, so InstCombine turns the `fcmp` of
`uitofp`/`sitofp` into an `icmp` on a wider integer type: no VFP code is left. In `CCarCtrl::UpdateCarOnRails` all four
columns of the line (the load at the cast's operand, the `>=`, the first member and the `+`) fit this spelling and
none of the `(Int64)` ones (`(float)` doesn't fold: it isn't exact).
