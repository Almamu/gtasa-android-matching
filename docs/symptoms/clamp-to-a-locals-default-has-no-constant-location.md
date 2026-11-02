# A clamp that only assigns below the limit, keeping the local's default

Family: 4.6

**Symptom:** two copies of a clamp (`if (x >= 1.0f) x = 1.0f;`) are tail-merged by BranchFolder in ours, so neither is
if-converted, where the original keeps both (the second as `it ge; vmovge`); and the original's location list for the
clamped local has no constant range starting in the clamp's then-block, while ours has `=1` there.
`CCarCtrl::TestCollisionBetween2MovingRects` (`MaxVal1`/`MaxVal2`).

**Try:** the local starts each pass at the limit (`MaxVal1 = 1.0f;` before the axis), and the clamp assigns it only
when the new value is under the limit: `if (CrossVal < 1.0f) MaxVal1 = CrossVal;`. The original's `vmov s22, s3` then
is a phi copy on a split critical edge (no `dbg.value`), and the two copies stay apart. Read the other locals' lists
too: there `CrossVal` (the cross product in the draft) followed every computed `MinVal`/`MaxVal` value, a temporary
assigned before each of them, and `ChangeInDist` held both axes' speeds (the last hoisted assignment wins in the
preheader).
