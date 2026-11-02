# Stacked case labels reround the case blocks' frequencies

Family: 4.1

**Symptom:** A big jump-table switch (dozens of cases, each one call) matches but for where some case blocks go. The
original lays them out as the multi-value targets, then most cases in ascending value order, then a second ascending
run of a dozen cases, and ours has one case in the second run that the original has in the first, with its neighbour
the other way round. Empty labels and case order change nothing. The `-debug-only=block-placement` trace shows the
cause: every single case gets a frequency of 1/N, but the integer frequencies round to 127 or 128. This depends on
the low bits that `BlockFrequencyInfo`'s dithering distributor gives each successor in reverse post-order (the
reverse of the jump table's order), and placement takes the 128s first.

**Try:** Look for two cases with identical bodies written apart (`case A: f(); break; case B: f(); break;`) and stack
their labels (`case A: case B: f(); break;`) if the line table allows it: one call and one inlined copy in the DWARF,
with the extra label line in the gap. One successor of double weight instead of two changes the dithering for every
case below the higher value, and leaves the cases above it alone. `CEventHandler::ComputeEventResponseTask` (#1208):
stacking `EVENT_ATTRACTOR`/`EVENT_SCRIPTED_ATTRACTOR` (their call is five lines after the previous case's call, while
the other cases are four apart) moved case 42 to the second run and 43 to the first, as in the original. The
original merges the two bodies anyway (one block for 27 and 48), so the code alone doesn't show it.
