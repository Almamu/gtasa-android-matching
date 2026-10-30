# Range check that skips a large region to the function's tail

Family: 4.2

**Symptom:** the original tests a byte field against a range right before a block of code (`subs r0, r1, #1; uxtb r0,
r0; cmp r0, #6; bhi.w <tail>`) and jumps straight to the function's last statements when it fails, skipping code that
ours runs for every value; the line table gives the test a line of its own, before the next statement's (an inlined
call's `DW_AT_call_line` names that one). Ours has no such test and is a few dozen bytes off, with blocks around it laid
out differently.

**Try:** an `if` that lists the values around the whole region (the code from that line down to the tail), e.g.
`if (RopeType == 1 || RopeType == 2 || ... || RopeType == 7) { ... }`; `RopeType >= 1 && RopeType <= 7` and
`RopeType != 0 && RopeType < 8` give the same code. A `switch` with all the values as stacked cases gives a jump table
instead. `CRope::Update` (Ropes.cpp): the test sits where `DoControlsApply()`'s inlined compares start, but the
DWARF's call line for `DoControlsApply` is four lines later; the region runs to the `bUpdatedThisFrame` check at the
end (the values are the rope types that get a hook object in `CreateHookObjectForRope`).
