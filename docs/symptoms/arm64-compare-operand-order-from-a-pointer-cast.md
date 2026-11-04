# A pointer comparison's operand order on arm64 follows which side has the cast

Family: 4.4

**Symptom:** a test of a call's result against a member pointer, `if (FindPlayerPed(-1) == m_pParentPed)`, is `cmp
x8, x0` (the member first) in ours and `cmp x0, x8` (the call first) in the original; the rest of the function, and
all of armv7, match. The callee returns a derived class (`CPlayerPed *`) and the member is a base (`CPed *`).

**Try:** put the cast on the other side. The implicit derived-to-base conversion is a cast on the call's value, and
InstCombine moves the uncast operand (higher complexity) to the left; casting the member instead,
`FindPlayerPed(-1) == (CPlayerPed *)m_pParentPed`, keeps the call first. The column of the member's load showed text
before it (38, against 26 for the plain spelling). `CAEPedAudioEntity::HandleFootstepEvent`.
