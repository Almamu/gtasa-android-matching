# A block's constants at function scope with no location are static locals

Family: 4.11

**Symptom:** two locals' phis (two `mov #-1` into a join, the order two registers get their constants) come out
swapped, and only declaring the two in the order the DWARF contradicts fixes it. In the same function the DWARF lists
some constants (`TEST_CAR_LINE_COL_MIN_CHANGE` and the like, declared inside a nested block) at the function's scope
with no location, and `tools/dwcmp.py --scopes` puts them in a block in ours.

**Try:** declare those constants `static const float` (or `static float` when the DWARF types them plain `float`).
LLVM 5 lists a block's static locals at the function's scope, an automatic one stays in its block. As automatic
locals they are extra allocas in mem2reg's list and change the order it builds the other locals' phis in
(`tools/m2rorder.py --search` lists deleting them among the changes that give the original's order). In
`CAutomobile::ProcessEntityCollision` (Automobile.cpp, lines 8155-8182) `nNoOfTris`/`nOtherNoOfTris` matched in the
DWARF's order once the four constants were static; `ProcessControlInputs`'s `HB_REARSTEER_*` are the same case. The
statics leave no symbol.
