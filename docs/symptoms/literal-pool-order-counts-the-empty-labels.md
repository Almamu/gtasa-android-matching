# The literal pool's order counts the empty case labels

Family: 4.1

**Symptom:** a switch with its cases in the line table's order, and empty labels in a gap where the line table has
free lines, builds the same code as the original but for the literal pool: one entry sits elsewhere in the function's
end pool (here a GOT word of an inlined `TheCamera` load before the float constants instead of after them), which can
also move a far `vldr` between a constant island and the end pool. The relocations come out in the same order, so
`tools/emptycases.py`'s relocation check doesn't see it; compare the pools (`tools/anno.py` with and without `--obj`).

**Try:** read the case list from the pool. Instruction selection visits the blocks in reverse post-order, which takes
the switch's successors from the *last* case of the list to the first, so the end pool's entries (each created at its
first use) list the cases' constants in reverse case-list order. Find which case first uses each misplaced entry and
work out where the empty labels must have put it: each label takes the list's last case by then, so the number of
labels decides which cases move. `CCamera::IsItTimeForNewcam` (#813): six labels for the unhandled 9-14 (in the
50-line gap between case 8 and case 15) moved cases 29..24 into the gap; the pool wants 24 (whose inlined
`Process_DW_DogFightCam` loads `TheCamera`) still last, so five labels (lone or stacked, any five values) match.
