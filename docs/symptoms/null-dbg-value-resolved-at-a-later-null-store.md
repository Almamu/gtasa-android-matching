# A pointer local's only location is a later NULL store's register

Family: 4.11

**Symptom:** a pointer local has a single tiny location range in the original, a register holding 0 at an unrelated
`p[i] = NULL;` store inside a later loop (bameshop's `TriStripMeshGenerate`: `outMeshInfo` in r10 at
`outMeshes[i] = NULL`), and none in ours.

**Try:** an earlier `= NULL` of that local, usually its declaration's initialiser (`RpMesh *outMeshInfo = NULL;`).
SelectionDAG can't lower a `dbg.value` of a null pointer constant (it isn't a `ConstantInt`) until that constant gets
a node; the entry stays "dangling" across blocks (`DanglingDebugInfoMap` is only cleared per function) and is emitted
at the next use of the same typed null constant, in reverse post-order. Only the last such `dbg.value` before the
use survives, so the local whose `= NULL` comes last before the first use of that null wins. A trailing
`x = NULL;` after the last use never resolves and leaves no location, so it can't be told apart this way (but see
mem2reg's quick path, `dead-stores-to-const-locals-reorder-loop-phis.md`).
