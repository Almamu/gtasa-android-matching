# arm64 merged tail call counts in the scheduler

Family: 4.3

**Symptom:** one `case` of a switch differs on arm64 in instruction order and registers only, and with them the tail
merge of its last store; every IR order tried fails, and the block's input to the machine scheduler is right. The
original's row for the block's end and its shared epilogue is line 0, though ours has a line of its own for the call
after the switch. `CMenuManager::CheckSliderMovement`: the mouse case has 15 instructions before the scheduler, the
original's order needs `REG-MAX` picks, and `GenericScheduler::initPolicy` tracks pressure only above half the
allocatable integer registers: 16 instructions and more on arm64.

**Try:** look for an instruction that exists when the scheduler runs and is gone from the final code. Check with `call
void @llvm.aarch64.hint(i32 0)` at the block's start in the IR: if everything else in the block falls into place
(`-debug-only=misched` prints `RegionInstrs` and `ShouldTrackPressure`), the block is short by one. A shared call
after a `switch` written in every case is that instruction: `mov x0, x19` for the tail call stays in each case's region
until branch folding merges the copies, which also gives the line 0. `SaveSettings();` in each case fixed this.
