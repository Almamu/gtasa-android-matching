# `f() == false && g == 0` merged into one compare pair

Family: 4.8

**Symptom:** the original makes a call, loads a global (its address loaded before the call), and tests both with
`cmp r1, #0; it eq; cmpeq r0, #0; bne`; ours tests the call's result, branches, then loads and tests the global.

**Try:** compare with literals instead of negating: `CCullZones::PoliceAbandonCars() == false && CGame::currArea ==
0` merged where `!CCullZones::PoliceAbandonCars() && !CGame::currArea` didn't (`CPlayerInfo::Process`'s chase
value).
