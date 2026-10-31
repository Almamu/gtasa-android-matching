# A jump table entry shows which case a body belongs to

Family: 4.1

**Symptom:** the original's `tbb`/`tbh` table covers one more value than ours (`cmp r0, #9` against our `#8`), and an
empty `case` added for the missing value is dropped.

**Try:** read the table's entries (`tools/anno.py`, or `tools/switchcases.py`): the extra value may have a real body
and another value fall through to the end. In `CBmx::ProcessAI` (#186) status 8 went to the end of the switch and
status 9 to the brake/handbrake body the draft had labelled `STATUS_PLAYER_REMOTE` (8): the label was a logic slip,
`case STATUS_PLAYER_DISABLED` (9) on that body gives the original's table.
