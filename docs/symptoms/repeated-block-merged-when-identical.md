**Symptom:** the original has a long block twice (a loop body, then the same code once more after the loop), and
ours is much shorter: our build folds the two copies into one block that the loop jumps into.

**Try:** look for what differs between the original's two copies and reproduce it; identical copies get merged, the
original's weren't identical. In `CPostEffects::UnderWaterRipple` the copy after the loop sets the two vertices'
colours in the other order and uses the raw `sin()` without the `* xoffset` of the loop's copy; written that way, the
function came out at the original's size.
