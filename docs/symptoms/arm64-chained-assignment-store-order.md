# arm64: a chained assignment stores the inner member first

Family: 4.3

**Symptom.** Two stores of one value come out in the other order on arm64 only (`str s0, [x19, #0x6ac]` before
`#0x6b0`); armv7 matches either way.

**Cause.** `m_nMaxHealth = m_nHealth = f();` assigns `m_nHealth` first, and arm64's scheduler keeps source order where
armv7's hid it. The line table shows two lines, the outer member's first.

**Fix.** Two statements, `m_nMaxHealth = f(); m_nHealth = m_nMaxHealth;` (`CPlayerPed::CPlayerPed`).
