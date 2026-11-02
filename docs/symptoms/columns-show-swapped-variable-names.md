# Columns show that two variables' names are swapped

Family: 4.11

**Symptom:** a draft matches only with an odd declaration order of two locals declared on one line (`float
RoadWidthRight, RoadWidthLeft;`), and `tools/dwcmp.py` reports the two in the other order (`order:` line).

**Try:** read the columns of the statements that use them: names of different lengths move every later column. In
`CCarCtrl::ClipTargetOrientationToLink` the `-=` columns (16 and 17), the `*` after the width in the four `Point*`
lines (54 against 55) and the `+=` of the width (17) all said the draft had the two names swapped throughout. With the
names swapped back, the natural declaration order `float RoadWidthLeft, RoadWidthRight;` matches and the DWARF's
order agrees. The same columns showed `RoadWidthLeft = pLink->LanesFro * 0.5f;` on its own line (the load at column
19), not a chained `a = b = ...`, and a `MAX(...) + Old` (the `vmax` at the macro's column 25) instead of
`Old + CMaths::Max(...)`.
