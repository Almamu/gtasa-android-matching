# A member test written first keeps the member's address in a register

Family: 4.9

**Symptom:** the original computes a member's address once (`add.w r5, r9, #0x450`, in two predecessor blocks) and
loads it later as `ldr r0, [r5]`, where ours loads `ldr.w r0, [r9, #0x450]` each time. Register allocation differs
across the whole function: the original keeps another pointer in a high register and spills one we keep (ours 116
bytes short in `CPlayerPed::SetRealMoveAnim`).

**Cause:** in the original, the member is read before a pointer test that jump threading resolves on some paths, so
the GEP sits in a block above the test and dominates the later reads of the same member, which GVN folds into it.
Threading the path where the pointer is known NULL past the test duplicates that block, and the SSA update leaves a
phi of addresses with the same incoming value twice. CodeGenPrepare's `optimizeMemoryInst` gives up on an address
reached twice through phis (`Visited` check, no consensus), so the address isn't sunk into the loads and stays a
live value. Written `if (pStartWalk && GetMoveState() == PEDMOVE_SPRINT)`, each read has its own GEP in its own block
and each is folded into its load.

**Try:** test the member first. The line table showed how: the call in the body (`SetMoveState(PEDMOVE_STILL)`, line
1508) is two tabs deeper than its `if` (1505), and the compare has the `if`'s column, so it's the last operand. That
fits `if (GetMoveState() == PEDMOVE_SPRINT) { if (pStartWalk) SetMoveState(PEDMOVE_STILL); }`. The inner pointer test
left no code. That one change gave the original's register allocation for the whole function (first difference from
+0x34 to +0x724).
