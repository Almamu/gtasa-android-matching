# `cmp #0; bne` from loop-body locals declared after an inner loop

Family: 4.11

**Symptom:** inside a loop, one test is `cmp rN, #0; bne` in the original and `cbnz` in ours, and the original's
DWARF has the loop counter's location list starting at that branch (the counter is a phi whose `dbg.value` dangles,
`cbz-blocked-by-a-dangling-dbg-value.md`), while ours starts it at the counter's first use. The loop body's address-
taken locals (`float X, Y, Z; Int32 Station;` filled by an `sscanf`) are declared at the top of the body in the
draft.

**Try:** declare those locals where the DWARF's `DW_AT_decl_line` says, e.g. after an inner `while` that copies a
line (`CTrain::ReadAndInterpretTrackFile`, lines 425/426 after the loop at 419). Their `lifetime.start` markers and
bitcasts then sit in the block after the inner loop instead of the loop header, which changes the SelectionDAG order
the header's dangling `dbg.value` of the counter carries into the block that resolves it; with the DWARF's
declarations ours emitted the `DBG_VALUE` after the compare too and the function matched. The exact order arithmetic
(which block's instruction count decides it) is **unconfirmed**: compare `ScheduleDAGSDNodes::EmitSchedule`'s
placement with `-mllvm -print-after-all` on both shapes to confirm it.
