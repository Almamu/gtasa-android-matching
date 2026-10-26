**Symptom:** a test that both arms of an `if`/`else` start with (`plane->rightValue < GETCOORD(sup, plane->type)`)
is computed once before the branch in ours, where the original computes it separately in each arm, after loading
something else first.

**Try:** move a statement that only one arm needs (and that the original's code loads first) ahead of the shared
test in that arm, e.g. `spSect = plane->leftSubTree;` before `if (plane->rightValue < ...) push right;`
(`WorldAtomicSync`, `WorldLightSync`, `wip/RWMBR/SDK/world/baworobj.cpp`). SimplifyCFG only hoists instructions
that both arms start with.
