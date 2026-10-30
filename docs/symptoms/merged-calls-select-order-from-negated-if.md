# Two calls merged into one with a select in the wrong order

Family: 4.4

**Symptom:** One call whose argument is picked by `ite ne; movne r0, #0x16; moveq r0, #4` in the original; ours
has `ite eq; moveq r0, #4; movne r0, #0x16`. The DWARF lists two inlined copies of the callee at different lines
(here `GenerateNewOne_WeaponType` at 3709 and 3713), so the source has two calls that LLVM merged.

**Try:** Write the two calls as an `if`/`else`, then flip the condition and swap the branches until the select
comes out right. `CPed::CreateDeadPedWeaponPickups` matched with `if (!m_nPedFlags.bDeathPickupsPersist)` and the
`PICKUP_ONCE_TIMEOUT` call first. A ternary in a single call and the positive test with the mission call first both
gave the reversed select.
