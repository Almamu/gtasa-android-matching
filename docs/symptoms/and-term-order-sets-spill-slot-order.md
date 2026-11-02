# And-term order sets the spill slots' order

Family: 4.9

**Symptom:** a function with the original's instructions, but its frame 8 bytes larger (`sub sp, #0x90` against
`#0x88`), every stack slot above the spills shifted, one long-lived float in another callee-saved register (and so
the post-RA scheduler hoists its load to another place) and a run of `s18`-`s25` assignments permuted. `dwcmp.py
--frame` shows the same spill slots in another order: StackSlotColoring hands out slots by spill weight (the summed
block frequencies of each slot's stores and reloads), and one value's slot (`fTempLength`, reloaded in a later `if`)
weighs more or less than its neighbours', so the 8-byte slots land unaligned and leave padding.

**Try:** the order of the terms of an `&&` whose tests LLVM reorders anyway: the code tests them in the same order
both ways, but the blocks' frequencies differ. `CCam::Process_FollowCar_SA` (Camera.cpp) matched with
`(nType == 0 || nType == 1) && fTargetAlpha < Alpha && fTempLength >= fCamDistance` (the original's line table puts
the `Alpha` load's column before the second `&&`'s), where `... && fTempLength >= fCamDistance && fTargetAlpha < Alpha`
gave the same instructions in another frame. Probing every `if` with `__builtin_expect` shows how sensitive the
frame is: about a third of the probes flip it. Why the reordered `and` gets other probabilities is **unconfirmed**
(compare `-debug-only=block-freq` of both shapes with `tools/cc-debug.sh`).
