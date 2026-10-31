# An identity matrix whose flags are stored as -1 is RenderWare's macro

Family: 4.3

**Symptom:** an `RwMatrix` local is set to the identity before `RwMatrixRotate`: twelve float stores in an order
ours doesn't reproduce, plus `flags = 0xffffffff`, all on one line and column in the original (column 2, a
statement). Ours, twelve member assignments and `matrix.flags = -1`, schedules the stores differently (same size).

**Try:** `RwMatrixSetIdentityMacro(&matrix);` (`bamatrix.h`). Its `flags = flags | (IDENTITY | ORTHONORMAL)` on an
uninitialised local folds to -1, and the chained assignments give the original's store order.
`CRenderer::RequestObjectsInDirection` (Renderer.cpp) matched.
