# A field stored through an accessor reorders later loads of it

Family: 4.11

**Symptom:** Same size, every call and branch aligned, but a later expression that reads a vector field computes its
components in another order (`y` before `x`: the loads, subtractions and their registers trade places), and the
optimised IR already has `x` first, so no reordering of that expression's source helps. `tools/dwcmp.py` reports
`calls-extra` for an accessor (`CMatrix::GetUp`) the original has no inlined record of, and the store's line-table
column is the `=` right after a direct member (`pNewPane->Matrix.tx = ...`), well before where
`GetTranslate().x =` would put it.

**Try:** Write the stores the columns say, as direct members (`Matrix.xx/yx/zx`, `xz/yz/zz`, `xy/yy/zy`,
`tx/ty/tz`), keeping the accessor where a whole vector is passed (`CrossProduct(Matrix.GetRight(), Matrix.GetUp())`,
`Matrix.GetTranslate() - CollisionPoint`). Through the accessor `y` and `z` are `gep float, &tx, 1/2`, which the later
reads share; as members they are field GEPs of their own, which changes Loop Strength Reduction's expansions and the
SelectionDAG the later block gets. `CGlass::GeneratePanesForWindow` matched (#1222), both subtractions at once.
