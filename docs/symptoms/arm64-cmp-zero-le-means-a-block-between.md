# `cmp #0; b.le` against `cmp #1; b.lt` means a block sat after the test at ISel

Family: 4.2

**Symptom:** arm64 only, one loop guard or size test: the original has `cmp w8, #0; b.le`, ours `cmp w8, #1; b.lt`, the
same target and everything else aligned. Ours is the IR's `icmp sgt x, 0` with its true successor next (ISel inverts it
and `x <= 0` becomes `x < 1`). The original's true successor wasn't next: ISel emitted `b.gt`, and block placement
inverted that to `b.le` later.

**Try:** look for what sat in between: a block that was emptied later, or a threaded copy. `RpGeometryRemoveMorphTarget`:
`srcData = (RwUInt8 *)geometry->morphTarget + (sizeof(RpMorphTarget) * geometry->numMorphTargets)`, from the columns
(850:36 is the member right after the cast, so no parenthesis; 850:48 the `+`), gave it; what sat in between there is
**unconfirmed**. `_rpGeometryNativeWrite`: the threaded copy of the `malloc` block, seen in `-print-machineinstrs` as
`Bcc 12` (gt) and a `B`, see `jump-threading-cost-from-a-size-spelling.md`.
