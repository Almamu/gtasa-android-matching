# A negated product written first lets both arms' call hoist

Family: 4.4

**Symptom:** both arms of an `if (p)` call `sinf(heading)`; the original calls it once, before the test (the test's
load comes after the call), where ours calls it in each arm because one arm reads `p->x` before the call.

**Try:** write that arm with the call first, `-a * CMaths::Sin(h) + p->x` (InstCombine turns it into `p->x - a*sin`,
the original's `vsub`), so both arms start with the same load and call and SimplifyCFG hoists them
(`CTaskSimpleJump::Launch`, lines 2101-2104).
