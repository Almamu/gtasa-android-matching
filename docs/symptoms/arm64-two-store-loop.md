# arm64: two zero stores scheduled earlier than their statement (a two-iteration loop)

Family: 4.3

**Symptom:** armv7 matches; on arm64 the original's `stp xzr, xzr` clearing two adjacent pointers comes before the
stores of statements written earlier (an `m_NumPoints++` and a member store), ours after them, though the line
table has the same statement order on both sides. The line table shows a gap of two lines around the clearing
statement.

**Try:** a loop: `for (Int32 i = 0; i < 2; i++) a[i] = NULL;` instead of `a[0] = a[1] = NULL;` (or two
statements, which don't help). The loop is unrolled late, so its stores reach the scheduler in another order.
`CCover::AddCoverPoint` (cover.cpp) matched on both architectures with it.
