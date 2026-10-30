# A dead counter's increment reorders the loop preheader

Family: 4.9

**Symptom:** a loop's preheader sets the same registers in another order (`mov.w sb, #0` and the spills of the
vectoriser's trip counts swapped), same size; no statement order of the live code changes it.

**Try:** a local the DWARF lists but the code never reads (`UInt8 NumberOfSubstringsInserted` in
`CMessages::InsertStringInString`) still shapes the code: declaring it, counting it before `CharLoop += 3` and
declaring `UInt16 CharLoop, NewCharLoop, ...` in that order matched; dropping it costs 8 bytes.
