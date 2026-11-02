# A getter re-read before a loop places LoopSimplify's split outer header

Family: 4.5

**Symptom:** a `while` loop whose latches LoopSimplify splits into an inner and an outer loop (a phi such as a seat
counter that only some paths change) has the outer latch's compare inverted against the original's: ours `cmp r, #5;
ble` to the outer header, the original `cmp r, #6; blt` (same layout, same size; the preheader's schedule differs a
little too). In ours the block just before the loop header in IR order is the previous loop's latch, so
`placeSplitBlockCarefully` moves the new `.outer` block after a latch inside the loop, and ISel sees the latch's
target as its layout successor. `else continue`, `for` and `do` forms of the loop give the same IR.

**Try:** a value initialised before the loop from a getter call instead of a local that already holds it (`CPed
*pLastFollower = membership.GetLeader();` where the draft had `= pLeader`). The re-read load stays in the block
before the loop (EarlyCSE can't forward it past the earlier loops' stores) until GVN, which runs after LoopSimplify,
so that block is the loop's dedicated preheader right before the header and the outer header is "well placed". The
inlined getter leaves no code, so the DWARF has no record of it (`tools/dwcmp.py` agrees either way).
`CGroupEventHandler::ComputeResponseLeaderEnteredCar` (PedGroup.cpp, #1275).
