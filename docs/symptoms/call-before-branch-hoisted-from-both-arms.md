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
