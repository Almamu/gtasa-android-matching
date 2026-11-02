# `bool b = false; ... b = true;` gives `DW_AT_const_value (1)`

Family: 4.11

**Symptom:** the original's DWARF has a `bool` local with only `DW_AT_const_value (1)` (no location list), which reads
as "never anything but true", but the code accumulates a hit flag that starts at 0 (`mov.w r9, #0`, `orr.w r9, r9,
r0`, `and r1, r6, #1` before the use).

**Try:** the plain `bool bFound = false; for (...) { if (...) bFound = true; } UpdateCompareFlag(bFound);` gives the
same `DW_AT_const_value (1)`: the `false`'s `DBG_VALUE` is dropped and the only one left is the constant `true`
(`CRunningScript::ProcessCommands2400To2499` case 2499, #1014). Compile and compare with `llvm-dwarfdump --name=...`
before taking a const value as evidence against a draft.
