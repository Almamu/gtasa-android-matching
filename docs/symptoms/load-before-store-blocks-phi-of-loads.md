**Symptom:** a tree walk keeps a pointer to the next node's *slot* in a register and loads through it at the top
of the loop (`ldr r6, [r4]`, with `r4` set to `&node->left` or `&stack[n]`), where the original keeps the node
itself and loads the children with one `ldrd`.

**Try:** load the child before the store that pushes its sibling: `spSect = plane->leftSubTree;
spaStack[++nStack] = plane->rightSubTree;`, not the other way round. InstCombine folds the loads that feed a phi
into one load of a phi of addresses only when nothing writes memory after them in their block; a load ahead of the
push can't be sunk (`WorldFindSize` inlined in `RpWorldStreamWrite`, `RWMBR/SDK/world/babinwor.cpp`).

The same holds for a pop: in `_rpWorldSetupSectorBoundingBoxes` (`RWMBR/SDK/world/baworld.cpp`) the world-sector
branch only matched with `sector = sectorStack[nStack];` before the `bbox = bboxStack[nStack];` copy, and
`RpWorldLock`, `RpWorldUnlock` and `RpWorldForAllWorldSectors` with the left child loaded before the push.
