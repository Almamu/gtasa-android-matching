# Two-constant test returned as a bool

Family: 4.2

**Symptom:** a function returning `x == A || x == B` (A, B adjacent) is a range check in ours (`cmp r1, #2; it lo;
movlo r0, #1`), while the original returns early for the first value and selects for the second (`cmp r0, #0; itt eq;
moveq r0, #1; bxeq lr; cmp r0, #1; it ne; movne r0, #0`).

**Try:** write it as an `if` with explicit returns, `if (x == A || x == B) return true; return false;`. The `||`'s
branches reach the backend as separate blocks and aren't folded into the range check. `CPed::IsPlayer` matched this
way where `return GetPedType() == PEDTYPE_PLAYER1 || GetPedType() == PEDTYPE_PLAYER2;`, a `switch` and two `if`s didn't.
The same goes for a bool after early returns: `CPed::CanUseTorsoWhenLooking`'s `mov.w r0, #0; it pl; movpl r0, #1`
only came from `if (state == A || state == B || m_nPedFlags.bIsDucking) return false; return true;`, not from
`return !m_nPedFlags.bIsDucking;` after the state test.
