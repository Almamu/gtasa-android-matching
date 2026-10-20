**Symptom:** every function matches, but the unit's `.text` is shorter than its piece's and `make` doesn't print
identical; the piece has a global function ours lacks (a small file-level helper whose body is also inlined into
its callers).

**Try:** define the helper without `inline` (`CVector2D RotatePoint(float, float, float)` in `sprite2d.cpp`): the
original emits the out-of-line copy and inlines it too. Compare the two objects' `FUNC` symbols (`readelf -sW`) to
find it.
