# A reload with no line-table row is GVN's PRE into a deleted loop's preheader

Family: 4.5

**Symptom:** after an if/else-if chain whose branches call something, the original reloads a global in a block that
the calls and the chain's fall-through path share, and that reload has no line-table row of its own (it continues
the previous row, often a tail-merged call's line 0); the paths that skipped the whole `if` reuse an earlier load of
it. Ours keeps the value from the chain's own test on the fall-through path and JumpThreading threads that path past
the next loop's first test (or reloads on every path), so the function is longer and registers differ. In this
compiler only GVN's load PRE inserts a load without a DebugLoc (`GVN::PerformLoadPRE`; JumpThreading's PRE copies
the load's line), and it needs exactly one predecessor without the value: a block joining those paths that
SimplifyCFG hasn't folded by the time GVN runs.

**Try:** a loop with no side effects at the end of the chain's block (`for (Int32 C = 0; C < 2; C++) {}`):
LoopDeletion deletes it but leaves its preheader, and SimplifyCFG doesn't run between LoopDeletion and GVN, so GVN
puts the reload there. `CHeli::UpdateHelis` (Heli.cpp, lines 1184-1193 of the original have no rows; a FAKEMATCH,
#966: the loop's counter, bound and body are unknown). An empty inline `asm` there gives the same bytes but a row
for the reload, which tells the two apart.
