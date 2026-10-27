**Symptom:** the original branches on a mode first (`cmp r2, #3; bgt`) and has a separate copy of a null-checked
test for each mode; ours null-checks once and selects which field to load (`it gt; addgt.w r0, r4, #0x18`).

**Try:** put the whole test, null check included, in each arm of the mode's `?:` (a macro like
`#define TRIFREE(t) ((attempt <= 3) ? ((t) && !(t)->used2) : ((t) && !(t)->used))`) instead of selecting only the
field; the arm order decides which copy falls through (`TriStripFollow`, `wip/RWMBR/SDK/world/bameshop.cpp`).
