# A call made before a test whose arms both start with it

Family: 4.4

**Symptom:** the original calls a function (`CPed::IsPlayer`) before a float test that the source evaluates first,
and both arms of the test use the result (`cmp r1, #1` in each), where ours calls it inside each arm. A call can't
be speculated, so it looks as if the source asks first.

**Try:** start both arms with the same call, as the line table suggests (the call has the line of the first arm's
`if`). SimplifyCFG hoists identical leading instructions of both successors, calls included, above the branch.
`CEventHandler::ComputeVehicleCollisionResponse` matched with `if (m_pPed->IsPlayer() == true && ...)` in the
speed-above-threshold arm and `if (((m_pPed->IsPlayer() == true && ...) || !m_pPed->IsPlayer()) && ...)` in the
`else if`: the first call of each is hoisted, the second one stays.

The same goes for an assignment both arms start with, inlined getters and all. `CPlayerPed::DrawTriangleForMouseRecruitPed`
(#160) computes the recruit's position plus 1 in z before the `GetPedType() == PEDTYPE_GANG1` test, but the DWARF
puts that `GetPosition` (and its `operator+`) at a line inside the `if` body, and the original reloads the matrix
pointer after the `cosf`/`sinf` calls in between, which ours, computing it once before the test, CSEs away. Writing
`pos = m_pMouseLockOnRecruitPed->GetPosition() + CVector(0.0f, 0.0f, 1.0f);` at the start of both arms matched; the
else arm's copy leaves no code, so the DWARF lists only one inlined `GetPosition`.
