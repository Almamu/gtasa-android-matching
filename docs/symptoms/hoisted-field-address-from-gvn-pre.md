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

**Also:** `DecodeDXTColorBlock` in `xboxtex.cpp` (#10) showed the same mechanism across an if/else: the shared
section after it reads `dxtBlock[4..7]` and `pixels[pitch * k + x]`, which only the else arm (its alpha stores)
already computes, so scalar PRE inserted the GEPs in the then arm and joined them with phis, and ours kept the
addresses on the stack (932 bytes against 874). The original recomputes them in both sections, so at GVN time the
shared section had a third predecessor that lacks them: the alpha stores sat in a conditional block of their own
(`if (doColorCompare) { ... }` inside the else, always true there and folded after GVN, no line-table row left),
which makes `performScalarPRE` give up (`NumWithout > 1`). The DWARF agrees on the nesting (fullAlpha's lexical block
covers the alpha stores but not the colour mix before them), not on the condition, so it is a FAKEMATCH (#1081
cleanup issue). An `else if (cond)` form folds before GVN and doesn't help. Once PRE was gone, the shared section
also had to index `pixels[pitch * 2 + 1]` like the alpha stores (InstCombine's `or` for the odd column) rather than
`(pixels + pitch * 2)[1]`, which only looked better while PRE was hoisting everything.
