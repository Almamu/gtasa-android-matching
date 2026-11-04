# arm64: a compound assignment's operands load in the other order

Family: 4.3

**Symptom:** armv7 matches, arm64 differs only in two loads swapped before an `fsub` (or `sub`) whose result is
stored back to the first operand: the original loads the right-hand operand first (`ldr s0, [x20, #8]` the damage,
then `ldr s1, [x19, #0x6ac]` the health, `fsub s0, s1, s0`); ours loads the stored-to member first.

**Try:** `a -= b` instead of `a = a - b`. clang emits a compound assignment's right-hand side before it loads the
left one; armv7's scheduler happens to hide it. `CPedDamageResponseCalculator::ComputeWillKillPed` (Events.cpp)
matched with `pVictim->m_nHealth -= m_fRawDamage;`.
