# Flag compared with 1 before an inlined or-chain

Family: 4.2

**Symptom:** a retry loop keeps a "duplicate" flag in a register (`movs rN, #1` / `movs rN, #0` on the paths that set
it) and tests it with `cmp rN, #1` right before an inlined helper's chain of range tests, all branching back to the
loop; ours jump-threads the flag away (each path branches straight back or into the chain) and comes out smaller.
The helper (`IsRemovedTrack`) is written with `|` between its range tests.

**Try:** set the flag from the helper in its own statement and loop on the flag alone: `if (IsRemovedTrack(x))
bDuplicateTrack = TRUE; } while (bDuplicateTrack);` (the inlined call's `DW_AT_call_line` is its own line, and the
`while` line carries the `cmp rN, #1`). The flag and the helper's `|`s become one `or` that SelectionDAG splits into
branches, flag first. Writing `!bTrackOK || IsRemovedTrack(x)` in the `while` doesn't keep the flag, and neither does
comparing with `TRUE`. Also compare the new index on the left (`Index == History[i]`): that also moved the index's
`sxtb` up to the call (ChooseMusicTrackIndex, ChooseIdentIndex, ChooseAdvertIndex, ChooseTalkRadioShow,
ChooseDJBanterIndexFromList in AERadioTrackManager).
