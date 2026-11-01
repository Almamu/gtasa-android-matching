# A constant case at the switch's end merges one-store tails it shouldn't

Family: 4.1

**Symptom:** a `switch` whose cases each end in `m_pX = new ...; break;` keeps, in the original, a `str r5, [r4, #off];
b exit` per case that called something between the `new` and the constructor (the pointer lives in `r5`), while ours
branches them all to one shared `str r5`; other tails (two inlined constructors' vtable stores) merge in another
order, and the function is a few bytes short. The original's `movs r0, #0` for the two `NULL` cases has no line
(two copies merged by BranchFolder).

**Try:** look for a case placed at the switch's end against the line table. BranchFolder merges *any* tail into the
block that falls through into the common successor (`ProfitableToMerge`'s `PredBB` rule, under the usual
3-instruction minimum otherwise); after the first round has merged a `= NULL` case at the end into an earlier one,
the exit's layout predecessor becomes another case, and in the next round its one-store tail takes the others'
(`-debug-only=branchfolding`: "Splitting BB#N, size 1"). `CEventHandler::ComputeSpecialResponse` (#116):
`TASK_COMPLEX_KILL_CRIMINAL`'s `= NULL` case belongs between KILL_PED_ON_FOOT and SMART_FLEE_ENTITY (the four lines
6421-6424 the line table leaves there), not after the last case; grouping it with `TASK_NONE`'s label also matches
but contradicts the line-less `movs r0, #0` and the line numbers.
