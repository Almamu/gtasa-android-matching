# A vector scaled as `f * v` where the original wrote `v * f`

Family: 4.11

**Symptom:** dwcmp reports `calls-missing: operator* x2` and `calls-extra: operator* x2` on the same line: the
original's DWARF has `_ZmlRK7CVectorf` (`operator*(const CVector &, float)`, which calls `operator*(float, ...)`)
inlined where ours inlines `_ZmlfRK7CVector` directly, often together with locals the draft doesn't have. The code is
the same size but registers and the order of the products differ.

**Try:** write the product with the vector first, and take the statement's shape from the line table's columns:
`CCover::DoLineCheckWithinObject` matched with `Point = (Point2 * W) + (Point1 * (1.0f - W));` (the `-` of
`(1.0f - W)` is line 803's first column, 43, which only the parenthesised form gives), the DWARF's locals (`Point`,
`Cross1-3`, `W`, `Side1-3`, `pTriangle = &pTriangles[C]`, whose `->m_nIndex1` is line 796's column) and `ABS`
for the weight (dwcmp's extra `CMaths::Abs`).
