# A multiply placed one inlined getter later in the original

Family: 4.6

**Symptom:** same instructions, but a float product (and the `vsqrt` feeding it) comes out after the next inlined
`GetMatrix()`'s `AllocateMatrix` test in the original, before it in ours; the add that uses the product has the same
operand order in both.

**Try:** swap the add's operands in the source. Reassociate orders a commutative operation's operands by rank
(`decompiling.md` §4.6), so `p * q + m.tz` and `m.tz + p * q` give the same `vadd`; what the source order still
decides is where the product is computed: written second, it is evaluated after the getter's branch and lands in
its join block, and MachineSink then moves the `vsqrt` down after it. `CWeapon::DoTankDoomAiming` (#196):
`ABS(pTank->GetMatrix().tz - (ppResults[i]->GetMatrix().tz + ShotGoingUpPerMeter * HorizontalDist))`.
