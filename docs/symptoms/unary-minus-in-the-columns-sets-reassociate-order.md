# A unary minus seen in the columns sets a product's operand order

Family: 4.6

**Symptom:** One of two near-identical functions (`CMatrix::RotateX`/`RotateY`/`RotateZ`) has a product with its
operands the other way round (`vmul s1, s0, s8`, the matrix component first, where the siblings have the sine first),
and no operand order in the source changes it: Reassociate ranks the operands by position and canonicalises every
commutative product the same way. The line table's columns for that statement sit one column further right than the
siblings' (`*` at 44 and `-` at 49 for 42 and 47).

**Try:** A unary minus: `tmp[1] = -sa * xx + ca * zx;` instead of `tmp[1] = ca * zx - sa * xx;`. The `fneg` makes
InstCombine/Reassociate rebuild the product as `xx * sa` and the add as the original's `vsub`. Count the columns of
each operator against a sibling that matches: one extra character before an operand is a sign (`RotateY`, #206).
