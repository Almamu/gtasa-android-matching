# A squared difference written in two statements on one variable

Family: 4.11

**Symptom:** a sum of squares such as `(mx->x - 1) * (mx->x - 1) + mx->y * mx->y + ...` has its loads and
multiplies in another order than the original's (Reassociate's operand order), and the DWARF has no temporary for
the difference. The line table puts the subtraction one line before the sum.

**Try:** reuse the result variable: `error_x = mx->x - ((RwReal)1); error_x = error_x * error_x + mx->y * mx->y +
mx->z * mx->z;` (`_rwMatrixIdentityError`, `bamatrix.cpp`, lines 842-849; its copy inlined into `RwMatrixOptimize`
still matches).
