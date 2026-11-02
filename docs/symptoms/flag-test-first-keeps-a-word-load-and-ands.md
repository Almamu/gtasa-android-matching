# Flag test written first keeps a word load and `ands`

Family: 4.7

**Symptom:** the original tests a flag word as `ittt ne; ldrne.w r0, [..]; ldrne.w r0, [r0, #0xcc]; andsne r0, r0,
#8; beq` (the whole test if-converted on an earlier compare). Ours narrows it to `ldrb` + `lsls r0, r0, #0x1c` + `bpl`
behind its own `beq`, 2 bytes shorter per test. The `lsls` form needs the `and` to have one use in the setcc's block
(ARM's `SelectCMPZ`, and `SimplifySetCC`'s load narrowing). The `bpl` can't share the earlier `beq`'s condition, so
the block isn't if-converted.

**Try:** write the flag test before the cheap compare it is `&&`-ed with: `|| (v.pHandling->mFlags & MF_IS_BIG &&
v.GetVehicleType() != VEHICLE_TYPE_PLANE)` instead of the type test first. Why it works is **unconfirmed** (not
traced): probably SimplifyCFG merges the two tests into one `and i1` after inlining, and SelectionDAG splits it back
into branches with the flag's `and` exported across blocks (so it stays a word `ands`), and MachineSink and
if-conversion then put it after the type test; `-print-after-all` and `-debug-only=isel` would show it
(`CCarEnterExit::GetPositionToOpenCarDoor` line 951; its columns, pHandling 15, mFlags 26, `&` 33, confirm the
order).
