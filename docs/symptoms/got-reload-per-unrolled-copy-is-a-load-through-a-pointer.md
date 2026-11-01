# A GOT load in each unrolled copy: the argument is read through a pointer

Family: 4.4

**Symptom:** an unrolled loop that calls an inlined `ThePaths.X(a[0], a[C])` reloads `ThePaths` from the GOT and
rebuilds `&ThePaths.pNodes[region]` in every copy (four more GOT loads, 40 bytes longer); ours computes the address
once, before the copies, and its join block is then too big for jump threading (another IsEmpty test). `a[0]` is a
local array (dereferenceable), so LICM hoists its load and the GEPs built from it out of the loop before it is
unrolled.

**Try:** pass the value through the pointer the function just stored it to: `*ClosestNode = aNodes[0];` then
`These2NodesAreAdjacent(*ClosestNode, aNodes[C])`. The load through a pointer argument is conditional (after the
`IsEmpty` test) and can't be hoisted, so each copy keeps its own GEPs; GVN still forwards the stored value.
`CPathFind::Find2NodesForCarCreation` (pathfind.cpp) matched (812 to 852 bytes).
