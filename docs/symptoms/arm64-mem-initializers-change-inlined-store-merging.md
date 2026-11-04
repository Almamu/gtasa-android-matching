# arm64: mem-initializers against body assignments change store merging in inlined constructors

Family: 4.3

**Symptom:** a constructor matches out of line, but where it is inlined (a `Clone`) the stores of its small members
merge differently on arm64: ours writes four bools with a 4-byte `str w9, [x19, #0x28]` and the following
`CVector2D` with an unaligned 8-byte `stur xzr, [x19, #0x2c]`; the original writes the bools and the vector's `x`
with one 8-byte `str x9, [x19, #0x28]` and `y` alone (`str wzr, [x19, #0x30]`, line `Vector2D.h:82`, an inlined
`CVector2D::operator=`). `CTaskSimpleDuck::Clone`, `CTaskSimpleDuckWhileShotsWhizzing::Clone` (TaskSecondary.cpp).

**Try:** the line table's columns: body assignments carry their `=`'s column (`m_bIsFinished = false;` at column 16
with one tab), mem-initializers the member name's (column 2 or 3); and an inlined `operator=` on the vector's line
means `m_vecMoveCommand = CVector2D(0.0f, 0.0f);` in the body. Written as body assignments, the `CTaskSimpleDuck`
constructor still matches out of line on both architectures and both `Clone`s match on arm64.
