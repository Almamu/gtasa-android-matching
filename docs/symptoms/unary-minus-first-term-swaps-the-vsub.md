# The line table puts a subtraction's terms in the opposite order from its vsub

Family: 4.6

**Symptom:** the original computes `B - A` (`vsub s0, sB, sA`), but the line table's columns put A's loads and
multiplies before the operator and B's after it. Writing `A - B` gives the opposite value (and a `vadd`, once the
negation inside B is folded), so `B - A` looked like the only match.

**Try:** `-A + B`: InstCombine turns `fadd(fneg A, B)` into `fsub B, A`, and B's inner negation stays where it is (the
original's `vnmul`). The pitch torque in `CVehicle::FlyingControl`:
`(-pFlyingHandling->fPitchMult*fPitchControl*fForwardSpd + pFlyingHandling->fPitchStabilise*a*CMaths::Abs(a))`. The
operator's column then belongs to the `+`.
