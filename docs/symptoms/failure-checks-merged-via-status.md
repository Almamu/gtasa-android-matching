**Symptom:** several failure checks in a loop (`RwStreamFindChunk`, then a read returning `NULL`) all branch to one
cleanup block in the original; ours has two identical cleanup blocks, and the function is longer. A check on a pointer
result is materialised as `it ne; movne r0, #1` before the next test.

**Try:** chain the checks through a `RwBool status` (the DWARF often has one): `status = RwStreamFindChunk(...); if
(status) { atom = Read(...); status = (atom != NULL); } if (!status) { cleanup; }` (`RpClumpStreamRead`'s atom, light
and camera loops).
