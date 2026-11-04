# Assignments before an `if` show in which order its tests fold

Family: 4.2

**Symptom:** arm64 hoists a `cset` pair in the other order, `and`s them the other way round or leaves a branch where
the original has `and`/`cbz`, and no order of the `&&` terms gives both builds.

**Try:** the values assigned before the `if`, so the `add` the test needs is there first. `CharsetProcessString` sets
`rectQuad` ahead of `if ((rectQuad.y < rasHeight) && (rectQuad.h > 0) && (rectQuad.x < rasWidth) && (rectQuad.w > 0))`
(all 24 orders of the inline `x + i * width` spelling miss one build or the other). A limit test written
`rectQuad.w > (rasWidth - 1)` instead of `>= rasWidth` moved the `sub` ahead of what LICM hoists after it.
