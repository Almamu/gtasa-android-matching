# Statement order in two arms sunk into selects

Family: 4.3

**Symptom:** The original computes an `if`/`else`'s two assignments with selects on field offsets (`it ne; movne r0,
#0xc` twice, then two loads from `[base, rN]`), all at the `if`'s line; ours keeps the branch, and one arm's load is
merged with a later block's.

**Try:** Swap the statements inside both arms. `WorldSyncCamera` (inlined into `WorldCameraSync`, baworobj.cpp)
matched with `spSect = pspPlane->rightSubTree; spaStack[++nStack] = pspPlane->leftSubTree;` (and the mirror image in
the `else`), not with the push first; ternaries and `!=` in place of `^` didn't help. The line table can't tell the
order: SimplifyCFG gives the merged instructions no line, and the selects take the branch's.
