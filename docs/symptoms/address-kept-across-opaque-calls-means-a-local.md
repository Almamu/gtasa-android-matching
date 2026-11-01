# An address kept across opaque calls means the source held it in a local

Family: 4.9

**Symptom:** the original computes `&p->m_pArray[i].m_field` once before an inner loop (keeping it in a spill slot)
and uses it after calls to out-of-line functions (`CColPoint::operator=`, matrix products); ours reloads
`p->m_pArray` after each call. The original also has a lone load of the member on a line of its own ahead of the
block's declarations (`CCollision::ProcessColModels`, line 6396, column 27), with no local declared on that line.

**Try:** a member reloaded after an opaque call can't be reused, so the source held the pointer in a local. If the
DWARF has no local for it, look for one at function scope with `[no location]` (only derived addresses survive, so
its own value has no location): here `pSphere = &pColDataA->m_pDiskArray[i];` (a `CColDisk` through the function's
`CColSphere *pSphere`), with the uses that have no line-table row of their own (`SetDataA(pSphere->m_data)`). The
column of the lone load is the member's, which fixes the statement's spelling and depth.
