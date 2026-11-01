# A loop's "found" flag ORed in as one bit (`orr` and a final `and #1`) is a C++ bool, not a Bool8

Family: 4.8

**Symptom:** a loop sets a flag when an element passes a chain of tests; the original computes the last two tests
unconditionally (`movge r0, #1`, `movle r1, #1`, `ands r0, r1`), ORs them into a register (`orr.w sb, sb, r0`) and
masks it before the call that takes it (`mov r6, sb; and r1, r6, #1; bl UpdateCompareFlag`). Ours keeps the flag
with a chain of conditional moves (`movle r1, #1`, `movlt r1, r6`).

**Try:** make the flag a `bool` (`bool bFound = false; ... bFound = true; ... UpdateCompareFlag(bFound);`) instead of
assigning `TRUE` to a `Bool8`: a `bool`'s phi is narrowed to `i1`, so `select c, true, x` becomes `or c, x` and the
last two tests merge into an `and`; an `unsigned char` flag keeps an `i8` phi and selects. The DWARF of
`CRunningScript::ProcessCommands2400To2499`'s case 2499 gives `bFound` only `DW_AT_const_value(1)`, so the exact
form is still open (#1014).
