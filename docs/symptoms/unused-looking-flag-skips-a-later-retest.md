# A flag that looks unused lets one path skip a later re-test

Family: 4.8

**Symptom:** one path into a common test jumps past it (`bne.w` to the block after the test) in the original, where
ours reaches the test again: the path's own earlier check already decided it (a `default:` that returns when
`DistSqr >= max * max`, then the common `if (DistSqr < max * max)`), but the two compares aren't the same value. The
DWARF lists a `bool` local that the draft never uses, with only `const=0` (`DW_AT_const_value (0)` or a one-entry
list), and the registers after the switch can differ too (other block frequencies reach the greedy allocator's region
split).

**Try:** set the flag on that path and test it first in the common condition: `bDrawShadow = true;` before the
`default:`'s `break` and `if (bDrawShadow || DistSqr < fMAX_SHADOW_DISTANCE * fMAX_SHADOW_DISTANCE)`. Jump threading
routes the flag's `true` edge past the compare and drops the phi with its `dbg.value`, so only the initial `false` is
left in the DWARF. `CShadows::StoreShadowForVehicle` (#1220): the branch targets and `pShadowTexture`'s register (r8
and a spill in each texture case instead of fp) both came out right. A branch-weight sweep that moves the first
difference (here `106 5:3` in the IR) points at the branch to look at.
