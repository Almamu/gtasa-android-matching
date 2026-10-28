# An inlined switch into an uninitialised local folds a different case into the default

Family: 4.1

**Symptom:** a `ComputeAnimID(int &animGroup, int &animID)` style helper (a `switch` on the door that sets `animID`,
with no `default`) matches out of line, but its inlined copies, whose caller declared `int animGroup, animID;`
without initialising them, use a lookup table of another size than the original's. The original's table has 3
entries and a default equal to the fourth case's value (`cmp r1, #2; bhi; ...; movw r6, #0x165`); ours has all 4 and
a default equal to some other case's value. The default is `undef`, and LLVM resolves it to one of the case values.
Which one depends on the order the cases were written in.

**Try:** permute the cases; the layout of the out-of-line copy doesn't show the order. In `TaskCarAccessories.cpp`,
every door switch (`CTaskSimpleCarOpenDoorFromOutside::ComputeAnimID`, the `eDoors` switch in its `ProcessPed`, and
the `ComputeAnimID`s of CloseDoorFromInside and CloseDoorFromOutside) matched only with `CAR_DOOR_LF` as the first case
(`LF, LR, RF, RR`). Any order with LF first worked. Adding a `default: break;` changed nothing.
