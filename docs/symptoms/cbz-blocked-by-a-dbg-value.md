# `cmp #0; beq` in the original where ours has `cbz` (or the reverse)

Family: 4.11

**Symptom:** everything matches but one short forward test, which is `cmp rN, #0; beq` in the original and `cbz`
in ours (2 bytes shorter), or the other way round.

**Try:** look at the debug info, not the condition. LLVM 5's constant-island pass folds `tCMPi8` + `tBcc` into `cbz`
only when the compare immediately precedes the branch; a `DBG_VALUE` between them (an inlined `this`, a local) blocks
it. Print the machine code with `-mllvm -print-after-all -mllvm -filter-print-funcs=F` and look between the two.
`CCarCtrl::DragCarToPoint` shows the effect; `CreateConvoy`'s vehicle type test is still unsolved (which
`dbg.value` the original had there is unknown).

Two more cases from `OSWrapperInt.cpp`: `ZIPFile::Initialize`'s header loop had a `buffPos` update between the test
and the branch until the loop was rebuilt from the line table (`while (true)` with the header read and `break` at
the top, `buffPos +=` at the lines the table gives); `NVEventGetNextEvent` needed the inlined `NVEventRemoveOldest`'s
`retVal` declared where the DWARF puts it (right after the lock) to get the original's `cmp r0, #0; beq`.
