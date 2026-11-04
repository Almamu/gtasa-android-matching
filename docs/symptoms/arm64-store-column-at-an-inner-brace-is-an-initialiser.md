# arm64: a group of stores on one line at the column of an inner brace is an array initialiser

Family: 4.11

**Symptom:** arm64 only (armv7 matches): an array of structs filled field by field (`a[0].x = ...; a[0].y = ...;`)
differs in a few products and their scheduling, and the original's line table has one line per element, every
store of the element at the same small column (one past the indentation), with the products' operator columns on
that line.

**Why:** an aggregate initialiser's element stores take the location of the element's `{`, and the whole
declaration spans one line per element. Written out as statements, the negated factors may also be spelled with a
shared negated variable (`-farPlane * x`, `-farPlane * y`), which arm64 keeps as one `fneg` and two `fmul`s where
the original has an `fnmul` per product (§4.6).

**Try:** `T a[N] = {{...}, {...}, ...};` with the operands in the columns' order. `CWaterLevel::ScanThroughBlocks`
(`{-pVw->x*farPlane, pVw->y*farPlane, farPlane},` per frustum point: stores at column 3, `*` at 11 and 28).
