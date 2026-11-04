# An inlined creator's statement order shows in its own out-of-line copy's line table

Family: 4.3

**Symptom:** arm64 only: a small function that calls a creator inlined (allocate, then a run of field stores) and then
overwrites some of its fields differs only in register assignment and store order: the callee-saved registers of the
parameters come out rotated (`x20`/`x21`/`x22` in another order) and one of the caller's stores sits in the middle of
the inlined stores instead of at the end. The creator's out-of-line copy matches on both builds whatever the order of
its statements, and every order of the caller's own statements fails.

**Why:** the out-of-line creator's stores to independent fields schedule the same in any source order, so its own bytes
say nothing. Inlined, DSE drops the creator's stores that the caller overwrites, and the caller's stores take the
places the creator's IR order leaves them; the pre-RA scheduler and the stores' live ranges then pick the callee-saved
registers. Both the creator's order and the caller's matter.

**Try:** read the order from the creator's out-of-line line table on both builds (`tools/lines.py --cols`), where each
store keeps its own line even though the bytes would match in any order: the `=` columns name the fields, and armv7's
`strd` pairs show lines arm64's `stp` merges hide. A local the DWARF lists (`void *ptr` for the `RwMalloc` result) goes
in too. `RtAnimInterpolatorCreateSubInterpolator` (rtanim.cpp) matched once `RtAnimInterpolatorCreate`'s stores
followed its lines 845-866 (`numNodes` first, `pNextFrame` before `currentTime`, `currentInterpKeyFrameSize`,
`currentAnimKeyFrameSize`, then `maxInterpKeyFrameSize`) and the caller's `parentAnimation` came before
`offsetInParent` (its lines 1839-1841); `RtAnimAnimationStreamRead` (`w23`/`w24` swapped) matched once the inlined
`RtAnimAnimationCreate` stored `numFrames` first (line 366, before `duration`, `flags`, `interpInfo`). The IR method
pointed there: moving the caller's `parentAnimation` store before the inlined `-1` store in the `-O2` IR matched.
