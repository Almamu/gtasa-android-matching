# A `mov w0, wzr` over the loop guard, or a block of its own

Family: 4.9

**Symptom:** the original ends with an extra `mov w0, wzr; ret` after the loop's `ret`, and sets `w0` in the preheader
too; ours sets it once before the guard's branch and shares the `ret` (8 bytes short).

**Try:** PHI elimination splits the guard's edge in both builds; BranchFolding then hoists the `mov w0, wzr` the two
successors start with. It stops if the preheader starts with another copy, so the loop header's phis must be the other
way round. `_rwImageFindNearestPaletteColor`: declaring `i` after `nearestColor` and `nearestError` on their line.
The DWARF only gives the line, so this doesn't contradict it (`mem2reg-phi-order`, §4.9).
