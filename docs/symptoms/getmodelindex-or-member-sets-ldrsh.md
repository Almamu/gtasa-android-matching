# GetModelIndex() against m_nModelIndex sets ldrsh or ldrh

Family: 4.7

**Symptom:** a model test chain (`model != 441 && model != 564`) loads the int16 index with `ldrsh` in ours and
`ldrh` in the original (or the reverse), sometimes with a register swap and a hoisted select further on.

**Try:** check which tests the DWARF has an inlined `GetModelIndex` for (`DW_AT_call_line`): `GetModelIndex()`
returns the int16 widened to uint32, while `m_nModelIndex` compared with a constant may narrow to an unsigned
16-bit load. `CAutomobile::BlowUpCar` matched with `m_nModelIndex` for the 441/564 tests and `GetModelIndex()` only
for the 488 one, where the DWARF has it. A test against `-2` compiled as `cmp 0xfffe` after `ldrh` is
`switch ((uint16)m_nModelIndex)` or the like (`CAutomobile::CAutomobile`).
