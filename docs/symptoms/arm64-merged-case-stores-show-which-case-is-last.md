# arm64: case stores merged on line 0 show which case comes last

Family: 4.1

**Symptom:** arm64 only: several cases of a `switch` that code follows end in `b S`, and `S` is one `str x22, [...]` on
line 0 that falls into the test after the switch. Ours keeps a store per case with that test copied after each
(`str x22; cbnz x20, ...; b ...`), and the function is a few instructions longer. The IR keeps one store per case
either way, so it isn't SimplifyCFG. armv7 matches either way.

**Try:** compare where each case's body is in the source, by the line table: a case in the wrong place shows as a line
out of step with its neighbours. The branch folder merges any number of instructions into a block that falls through
to the join, and the last case's block is the one that does. If that case ends in the shared store, the other cases
with the same register merge into it; if it stores something else, none do.
`CEventHandler::ComputeDraggedOutCarResponse`: `case TASK_NONE:` was last, storing `NULL`, while its store is on line
1241, three lines after the `switch`. Moved first, `TASK_COMPLEX_DESTROY_CAR` comes last and its `str x22` takes in
`STEAL_CAR`'s and both `ENTER_CAR_AS_PASSENGER` arms'. The cases that store `x21` keep theirs, as in the original.
`docs/symptoms/arm64-tail-merge-follows-the-block-before-the-join.md` is the same rule for two arms of an `if`.
