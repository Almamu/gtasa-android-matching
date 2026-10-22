**Symptom:** every function matches, but the unit's `.text` is shorter than its piece's and `make` doesn't print
identical; the piece has a global function ours lacks (a small file-level helper whose body is also inlined into
its callers).

**Try:** define the helper without `inline` (`CVector2D RotatePoint(float, float, float)` in `sprite2d.cpp`): the
original emits the out-of-line copy and inlines it too. Compare the two objects' `FUNC` symbols (`readelf -sW`) to
find it.

The same goes for member functions defined after their callers and inlined into them
(`CTaskAllocatorAttack::AllocateTasks`, `TaskIsFighting` in `taskallocator.cpp`; `tools/defsites.py` lists them as
`inline`, but `(other)`/`.cpp` lines in the listing show the out-of-line copy): with `inline` our object has a
`.text._Z...` COMDAT section for it that the piece doesn't (`llvm-objdump -h` on both), and the unit's layout
shifts.
