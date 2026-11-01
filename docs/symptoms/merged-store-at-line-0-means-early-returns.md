# A shared tail store at line 0 means early returns with their own store

Family: 4.2

**Symptom:** two paths of a function share a tail `str; str; strb; epilogue` in the original, the `strb` (the
function's last statement) with line 0; ours keeps the member's address in a register across the function (a GVN PRE
phi of two GEPs), spills another value for it and stores the vector with `strd` in two places.

**Try:** give each early path its own `m_bMoveControl = false; return;` (the line-0 store is the branch folder's merge
of those copies with the end's). Without the shared fall-through, GVN has no partially redundant address to PRE and
CodeGenPrepare folds `this + off` into each store (`CTaskSimpleUseGun::SetMoveAnim`'s ducking and stop paths).
