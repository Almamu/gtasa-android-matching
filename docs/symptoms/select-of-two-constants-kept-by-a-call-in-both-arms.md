# A select of two constants kept by a call repeated in both arms

Family: 4.2

**Symptom:** the original stores `x ? 4 : 0` as `ite ne; movne r1, #4; moveq r1, #0`, ours reuses the tested value
as the 0 (`it ne; movne r4, #4`, InstCombine's `X == C ? C : Y` canonicalisation), or the select's polarity is
inverted.

**Try:** look at the rows after the store: when the following call is attributed to the arms' lines, the call is
written in both arms and sinks late, after the last InstCombine, so the select stays of two constants. The line of
each constant gives the arm order. `CDarkel::DealWithWeaponChangeAtEndOfFrenzy` is `if (slot type ==
WEAPONTYPE_UNARMED) { chosen = 0; SetCurrentWeapon(chosen); } else { chosen = 4; SetCurrentWeapon(chosen); }`
(0 on line 950, 4 on 955, `MakeChangesForNewWeapon` on 958).
