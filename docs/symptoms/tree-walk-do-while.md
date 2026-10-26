**Symptom:** a sector-tree walk with a fixed stack (`while (stack >= 0) { if (sector->type < 0) {...; sector =
stack[stack--];} else {...push...} }`) is a few bytes longer than the original and keeps a second index or a pointer
into the stack array, where the original tests `cmp stack, #-1; bgt` once at the end of each path and loads the first
node before the loop. The original's line table puts that compare on the loop's closing line.

**Try:** a `do { ... } while (stack >= 0);` loop (`_rpWorldFindBBox`, `RWMBR/SDK/world/baworld.cpp`). The same walk
with a callback (`RpWorldForAllWorldSectors`) or a conditional free (`RpWorldLock`) matched as a `while`.
