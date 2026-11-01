# An instruction above statements on earlier lines: the post-RA scheduler, not the source order

Family: 4.9

**Symptom:** the original computes something before statements that come earlier in the line table, in the same
block: in `CStreaming::RequestModelStream` (#65) `totalSize += size` (line 2749) is the first instruction of the block
that stores `currentLoading[i]` and `bufferOffset[i] = totalSize` (lines 2742/2743), while ours does the add after the
stores. Everything else in the block is the same, apart from registers.

**Try:** look at the registers before moving statements. r300080 runs the post-RA list scheduler for Thumb2
(`ARMSubtarget::enablePostRAScheduler`), which reorders a block's instructions after register allocation, limited
only by the physical registers' dependencies. When the allocator gives the add a register of its own (the original's
`add.w r1, r12, r3`, with `str r3, [r0, #0x40]` still reading the old total), nothing keeps it below the store and
the scheduler hoists it; when the add overwrites its operand (ours: `add r5, r12` after `str r5, [r0, #0x40]`), the
anti-dependence keeps it after the store. So the position follows from the allocation: fix the allocation, not the
statement order. Moving the add in the IR within its block doesn't change the pre-RA order either (the
SelectionDAG scheduler places it), and moving it to an earlier block only matches through MachineSink, a shape the
line table doesn't support.
