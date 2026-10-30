# A member loaded once before a call where the original reloads it after

Family: 4.3

**Symptom:** The original loads a member (`m_fMass`) twice, once before a call and again after it, and multiplies
the call's result by the second load; ours loads it once before the call and reuses it (one instruction less, other
registers).

**Try:** Write the call's operand first so the member is read after the call: `DotProduct(GetSpeed(vecApplyPoint),
vecForce) * m_fMass`, not `m_fMass * DotProduct(...)` (`CWorld::TriggerExplosionSectorList`; the `vmul` still comes
out mass-first).
