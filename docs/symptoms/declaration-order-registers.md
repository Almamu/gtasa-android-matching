**Symptom:** a run of values updated together (running minima and maxima, accumulators) lands in the original's
registers in a different arrangement from ours; reordering the statements that update or initialise them changes
nothing.

**Try:** reorder the declarations (`tools/permuter.py` with one declaration per line between the markers). The
DWARF's local order isn't the declaration order. `CWaterCannon::PushPeds` (in `wip/`) needed `float MinX, MaxX, MinY,
MaxY, MinZ, MaxZ;`, where the DWARF lists `MaxZ` first.

It also decides commuted operands: the loop-carried locals become `phi`s in declaration order, and the multiply's
operands follow. `OpenGLRasterStreamGetSize` (`driver/mbr/bantexgl.cpp`, inlined into
`_rwOpenGLNativeTextureGetSize`) only gave `mla r0, r4, r6, r10` (stride times height) with `stride` declared before
`height`; no statement order changed it.
