# A same-size near miss whose branches go to other blocks

Family: 4.2

**Symptom:** a drafted function has the original's size (or within a few bytes) and `tools/idiff.py` aligns nearly
every instruction, but one conditional branch or `b` goes to a different block, or a predicated sequence (`itt mi`,
`movmi`, `strmi`) stands where the original branches, and no reordering of the source moves it.

**Try:** read where each of the original's branches lands (`tools/anno.py`, then the target's code) and check the
draft's logic against it before hunting for shapes: these were bugs in the draft, not codegen. In `Ped.cpp`,
`SpecialEntityPreCollisionStuff` also set `m_nPhysicalFlags.bSkipLineCol` for the lamp post, model 342 and model
441/594/564 cases (their `bSkipCol` store branches into the flag's block); `AttachPedToEntity` gives the weapon only
when it isn't unarmed but sets the chosen weapon and calls `MakeChangesForNewWeapon` regardless, and only the player
gets `SetPedState(PED_SNIPER_MODE)`; `SetModelIndex` tests `!CanUseTorsoWhenLooking()`. Each matched once fixed.
`tools/idiff.py ... MANGLED -n -m -b` lists them directly: every aligned branch whose target isn't the original's
through the alignment, with the lines of the branch and of both targets (`Physical.cpp`'s
`ProcessCollisionSectorList` had the ObjectDamage call and the `bSecondShift` return outside `if (nDone)`; `-b` shows
the `beq` at the `if` going into the ObjectDamage block where the original's goes to the next list node).
