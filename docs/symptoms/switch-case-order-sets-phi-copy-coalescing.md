# Switch case order decides which phi copy the coalescer keeps

Family: 4.1

**Symptom:** A `switch` that only assigns constants to locals is followed by a join. Every instruction matches,
but two case blocks order their moves differently, for example `vldr; vmov s20, s16; movs; mov` in the original
against `vldr; movs; mov; vmov s20, s16` in ours. The original's register copy comes before the case's
`DBG_VALUE`s, so instruction selection placed it, not PHI elimination. No order of the join's phis (IR surgery)
gives the original's moves, and the locals' location lists already match.

**Try:** Change the order of the case bodies in the source. All their lines are line 0, so the line table does
not fix it. Changing the case order changes the IR and machine block order. The coalescer visits the blocks in
that order. A constant shared by two phis (here 0.0) joins whichever phi register it reaches first, and the
other copy stays where PHI elimination puts it. In `CPlane::PreRender` (Planes.cpp, #1236), the landing-gear
switch matched only with 476 first and 553 last; 592 could go anywhere between them. A script that compiled
all 120 orders with `tools/cc-debug.sh` (about 1 s each) found this in two minutes.
