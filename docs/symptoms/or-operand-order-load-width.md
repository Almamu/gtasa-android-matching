**Symptom:** a flag test inside `a && (b || c)` loads a byte in ours (`ldrb`, `lsls #31`) where the original loads
the whole word and masks it (`ldr`, `ands r0, r0, #1`), and the blocks around it come out in another order (a test
laid out out of line, its target swapped with its neighbour's).

**Try:** swap the `||` operands so the memory test comes first: `(flags & 0x100) && ((pHandling->mFlags &
MF_IS_VAN) || !(flags & 0x60))`, and `(pHandling->mFlags & MF_IS_HATCHBACK) || (flags & 0x6000)` for the other test in
`CVehicleModelInfo::SetVehicleComponentFlags`. The compiled code still tests the cheap flag first.
