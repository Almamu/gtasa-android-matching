# A constant loop bound that is really an inline getter

Family: 4.5

**Symptom:** the original keeps a `while(i<N && ...)` header test at the loop top (it even runs `cmp #15` on the
constant 0 at entry) and threads a copy of it into the latch (`subs r0, r6, #1; cmp r0, #15`), while ours folds the
header test into the latch and rotates the loop (smaller), or keeps an extra test there when a flag is added to the
condition. The DWARF lists the bound as a `const int N` with `DW_AT_const_value`, so `const int N = 16;` looks right.

**Try:** initialise the bound from an inline call: `const int N = GetMaxNumPedsInRange();` (returning
`CEntityScanner::MAX_NUM_ENTITIES`) in `CPedIntelligence::FindRespectedFriendInInformRange`. With a literal, the
frontend folds `N` and the first SimplifyCFG (before SROA) folds the header's `load i; icmp` into the latch
(`FoldBranchToCommonDest`, one bonus instruction); with a call, the header has `load i; load N; icmp` (two), and after
mem2reg its phis block the fold for good. The inlined getter leaves no code, so the DWARF has no inlined subroutine
for it; look for a getter declared near the array's accessor in the reference header (`GetNearbyPeds()` /
`GetMaxNumPedsInRange()`), or an enum in the array's class (`MAX_NUM_ENTITIES` is in the unit's DWARF only when
some emitted code uses it).
