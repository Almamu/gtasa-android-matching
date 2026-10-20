**Symptom:** the original computes part of an `&&` chain into selects (`it eq; moveq`) before branching on an
earlier test; ours branches on each test in order.

**Try:** move that part into a local `bool8` declared before the `if`
(`bHideTimers = !bScriptForceDisplayWithCounters && m_BigMessage[4][0]` in `CHud::DrawMissionTimers`; the name is
ours).
