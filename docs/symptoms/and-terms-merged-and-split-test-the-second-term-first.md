# The second `&&` term's test comes first, with the first term's column

Family: 4.2

**Symptom:** two null tests of an `if (a && b)` run in the "wrong" order with the right registers and size, or ours
is longer: the original tests the cheap term (a value already in a register, a compare of a call's result) first and
loads the other in the second block, which has the condition's start column (`tools/lines.py --cols`) while the first
test has the `&&`'s column. The load in the second block uses `this` directly (`ldrne r1, [r4, #0x14]`), and the
NULL result of both failing tests is one `mov.w rN, #0` after the `itt ne; ldrne; cmpne` (if-converted).

**Try:** swap the terms: the source tests the loaded member first. SimplifyCFG's FoldBranchToCommonDest speculates the
cheap second test into the first block (`or i1 %b_test, %a_test`), Reassociate orders that `or` by rank, and
SelectionDAGBuilder splits it back into two branches in that order, so the source's first term (the load) lands in
the second block with its own column. `CTaskComplexSeekCoverUntilTargetDead::CreateFirstSubTask`'s
`if (m_pCoverPed && m_pTargetPed)` (16 bytes long and one register more as `m_pTargetPed && m_pCoverPed`: two
separate tests, and MachineCSE gave the inlined constructor's zero stores the second test's NULL).
