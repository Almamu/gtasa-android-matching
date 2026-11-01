# Statics read into locals first: GVN's reload order sets the merged values' registers

Family: 4.9

**Symptom:** two values merged after an `if (reset) { A = x; B = y; } else if (...) { A = ...; B = ...; }` (static
or member floats re-read right after the merge) sit in each other's registers across the whole function, every
instruction otherwise aligned; swapping the IR's phis changes little. The greedy allocator queues the two merged live
ranges with equal size, so the lower virtual register wins the first free register, and that numbering comes from
the order of the reloads GVN's load PRE inserts on the path that stores neither (the order it processes the loads at
the merge), not from the statements' order.

**Try:** compare the locals' location lists: a local that holds the static's raw value from the merge block's start
(`tools/locals.py`, `llvm-dwarfdump --name=F --show-children`) means the source reads the statics into the locals
first and converts them after; the read order is the one whose loads give the original's register order (IR surgery
on the PRE loads' order in the critical-edge block finds it). `CCam::Process_AimWeapon` (#122): `fAimAngleAlpha =
FIGHT_AIM_ANGLE_ALPHA; fAimAngleBeta = FIGHT_AIM_ANGLE_BETA;` then `fAimAngleBeta = DEGTORAD(fAimAngleBeta);
fAimAngleAlpha = DEGTORAD(fAimAngleAlpha);` (the conversions' operations all at the expression's first column: a
macro). `-debug-only=regalloc` shows the queue (`selectOrSplit ... w=`, equal weights) and the coalescer's
`Success: %vregA -> %vregB` chain back to the reloads.
