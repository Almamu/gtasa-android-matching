# Bitfield test widened when it is the middle operand of an and chain

Family: 4.8

**Symptom:** in `if (p->m_pVehicle && p->m_pVehicle != v && p->flags.bInVehicle)`, the original tests the bit with
`ldr.w r0, [r4, #0x484]; ands r0, r0, #0x100` (a 32-bit load), ours with `ldrb.w r0, [r4, #0x485]; lsls r0, r0,
#0x1f`; the compiled order of the tests is the same (`!=` first), so the source looks right
(`CEventVehicleOnFire::AffectsPed`).

**Try:** the order the columns give, even when the compiled code tests in another order: the load's column (45)
and the `ands` at the operand's start (27) put the bitfield before the `!=` (column 56): `p->m_pVehicle &&
p->flags.bInVehicle && p->m_pVehicle != v`. LLVM speculates the cheap `!=` into the null test's block, and the
bitfield test, now last, keeps the wide load.
