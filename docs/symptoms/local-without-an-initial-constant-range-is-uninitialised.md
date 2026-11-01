# Registers swapped around a loop: a local initialised where the original leaves it uninitialised

Family: 4.11

**Symptom:** a loop function 4 bytes short with its registers rotated (an argument in `r5` the original keeps in
`sl`, the loop's two swapped pointers in other registers); locals, blocks and the line table all agree. IR surgery
showed the two `select`s that swap the pointers in the other order fix most of it: the phi order at the join, which
mem2reg sets from how many of the function's locals take its quick path (`tools/m2rorder.py --search` said "add 1
quick-path before" the first loop local).

**Try:** compare each local's DWARF location list with ours (`llvm-dwarfdump --name=MANGLED --show-children`). In
`CCollision::CameraConeCastVsWorldCollision` the original's `ratio` starts in a register inside the loop, with no
`DW_OP_constu` range from its declaration, where ours started at `1.0f`: the source has `float ratio;`. Without the
initial store its only store (in the loop) dominates its only load (after it), so mem2reg promotes it on the quick
path, which reorders the other locals' phis; the function matched.
