# A bitfield compare as bic/uxtb means a merged `&&`

Family: 4.2

**Symptom:** the original tests a bitfield getter (`GetStatus() == STATUS_PHYSICS`) as `ldrb; bic r0, r0, #7; uxtb;
cmp #0x18` where ours has `ldrb; and r0, r0, #0xf8; cmp`, after a null test of a pointer (`cmp r5, #0; beq`), and
a block further down is placed elsewhere (branch weights). The null test's row has the condition's start column,
the compare the `==`'s column.

**Try:** put the getter first: `if (GetStatus() == STATUS_PHYSICS && pFire)`. The second block then holds only the
pointer test, so SimplifyCFG's FoldBranchToCommonDest merges the two into an `and`, and CodeGenPrepare splits it
back with the pointer test first. The byte `and` stays in the first block, so the second block sees an 8-bit value
of unknown high bits (`uxtb`), and MachineSink moves the load and `bic` down to it. Read the columns to tell the
order: in `\t\tif (GetStatus() == STATUS_PHYSICS && pFire)` the `==` is at column 19 and the condition starts at 7.
`CAutomobile::FireTruckControl` (see also `and-merged-when-the-second-test-was-loaded-first.md`).
