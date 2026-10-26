**Symptom:** a size computed for a loop (`sizeTC = sizeof(RwTexCoords) * numVertices`) is in a register before the
loop's guard in ours (clang reuses an earlier load through a phi), while the original loads `numVertices` again
after the guard (`ldr ntc; cmp #1; blt; ldr numVertices; lsls ...`).

**Try:** an explicit `if (count > 0)` around the block that computes the size and runs the loop:
`if (geometry->numTexCoordSets > 0) { const RwUInt32 sizeTC = ...; for (...) }` (`RpGeometryStreamRead`,
`RpGeometryStreamWrite`, `WorldSectorStreamWrite` in `RWMBR/SDK/world`).
