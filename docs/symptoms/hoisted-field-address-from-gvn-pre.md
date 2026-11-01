# A field's address is computed once above a branch and kept in a callee-saved register

Family: 4.9

**Symptom:** ours computes `addw r8, r4, #0x484` (a field's address) before an `if` and uses `[r8]` on both sides,
where the original addresses the field as `[r4, #0x484]` each time; a few extra instructions, a callee-saved register
more. In `CTaskComplexStuckInAir::ControlSubTask` (#175) the field was written in the `if`'s arm (an inlined
`SetIsStanding`) and again after the join: GVN's scalar PRE (`performScalarPRE`, which also PREs GEPs) put the
join's GEP on the critical edge, then SimplifyCFG's `HoistThenElseCodeToIf` hoisted both identical GEPs above the
branch (seen with the assertions build's `-print-after-all`: the `.pre` GEP after "Global Value Numbering", the
hoist after the next "Simplify the CFG").

**Try:** check the statement's nesting against the line table's columns before fighting the register: here the
writes after the `if` belonged one level up (they run on every path, and the original's other paths reach them too:
look where the original's branches go), and with the source's own structure there was nothing to PRE. Watch for
`if(` without a space (the condition starts one column earlier) when reading the depth.
