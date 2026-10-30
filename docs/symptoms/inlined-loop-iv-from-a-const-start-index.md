# Inlined loop counts from 0 where the original counts from the element size

Family: 4.5

**Symptom:** an inlined helper's loop over fixed-size records keeps two induction variables in ours (the index and
`index + 0x40` for the exit test, `vstr` of the converted value plus a second `vcvt` for the next iteration), while
the original keeps one that starts at the record size (`movs r2, #0x20`, `str r3, [r1, r2]`, one `vcvt`). The
out-of-line copy of the helper matches either way, so the helper's source looks right.

**Try:** read the DWARF of the inlined copy, not the out-of-line one: the inlined `IndexInArray` had
`DW_OP_constu 0x20` at the loop entry, and the line table's columns put `IndexInArray <` straight after `while (`. The
loop was `IndexInArray = sizeof(T); while (IndexInArray < size - sizeof(T))` with the previous, current and next
records at `IndexInArray - sizeof(T)`, `IndexInArray` and `IndexInArray + sizeof(T)`, not a 0-based index with
`IndexInArray + sizeof(T) < ...` (`CVehicleRecording::SmoothRecording` inlined into `Load`).
