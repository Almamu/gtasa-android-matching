# Negated `||` tests that share one `return false`

Family: 4.2

**Symptom:** On arm64 a function inlining a boolean helper is longer than the original: every failed test has its own
`mov w0, wzr; ret` (tail-duplicated), where the original's branches all go to one `return false` block, with the
inverse conditions (`b.gt`, `b.lt` against our `b.le`, `b.ge`). The helper's line has the member loads at the
members' columns and the branches at evenly spaced columns between them: the `||`s.

**Try:** The negated tests as an `if` with `||` and two returns rather than `return a <= b && ...`:
`CRect::DoesIntersect(const CRect &)` as `if (left > r.right || right < r.left || bottom > r.top || top < r.bottom)
return false; return true;` matched `CQuadTreeNode::InSector` (#1856; armv7 matches either way).
