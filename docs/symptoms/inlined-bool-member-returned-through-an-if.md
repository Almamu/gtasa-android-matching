# Inlined bool search returned through an if

Family: 4.2

**Symptom:** a function that returns an inlined bool helper (a search over a global's slots: `IsMember` = `IsFollower
|| IsLeader`) is much shorter than the original: ours keeps the unrolled search's branches (`cmp; itt ne; ldrne;
cmpne; beq` per pair, the last test on its own), the original computes every compare into a register (`moveq r3, #1;
orr.w r2, r2, r3` ...) and returns their `orr`, masked with `and r0, r0, #1` (`CPedGroups::IsInPlayersGroup`, 92
bytes against 164).

**Try:** `if (p->IsMember(pPed)) { return true; } return false;` instead of `return p->IsMember(pPed);`, with the
membership pointer in the local the DWARF lists (`CPedGroupMembership *pGroupMembership = ...;` on its own line,
the call one line below). The early `return false` above it then no longer shares the return phi, so SimplifyCFG
folds the whole search into one `or`.
