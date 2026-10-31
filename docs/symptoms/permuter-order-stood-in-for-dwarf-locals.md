# A permuter-found statement order stood in for the DWARF's locals

Family: 4.6

**Symptom:** a float function (rotation, quaternion, matrix product) only matched with its statements in an order
`tools/permuter.py` found: products computed late, a result stored between two temporaries, operands in an odd
order.

**Try:** `tools/locals.py BIN MANGLED` first: the DWARF lists the original's locals with their declaration lines, and
`tools/lines.py --cols` shows which line each product and store is on. `CMatrix::Rotate` (#205) has `float mat[9]`
(the rotation, three elements per line) and `float tmp[12]` (the product, one element per line, then stored four
lines of three): written that way, with `mat[2] = -say * cax;` (a negated factor, not `-cax * say`), it matched with
no search. `CQuaternion::Set(float, float, float)` (#207) matched with the DWARF's `cx`, `cy`, `cz`, `sx`, `sy`, `sz`
and the four products `cxcy`, `sxsy`, `sxcy`, `cxsy` declared in its order, then `w`, `x`, `y`, `z`.
