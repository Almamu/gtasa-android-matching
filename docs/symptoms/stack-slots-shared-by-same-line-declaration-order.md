# Two locals' stack slots swapped across branches: the declaration order on one line

Family: 4.9

**Symptom:** two `CVector`s declared on one line in one branch of a function (`CVector TargetCoors, Coors;` in
`CPlane::DoPlaneGenerationAndRemoval`'s heli branch, line 2120) get each other's stack offsets, while another branch
with the same kind of locals matches; everything else is identical. The DWARF lists the two in the same order
whichever way they are declared, so the listing doesn't decide it.

**Try:** swap the declarations on that line. StackColoring sorts slots by size (stable, so in alloca order) and
merges each with the next slot whose lifetime doesn't overlap; with `CVector Coors, TargetCoors;` the heli's Coors
took the plane branch's TargetCoors slot and its TargetCoors the plane's PlaneOrientation, as the original's offsets
say (`-mllvm -debug-only=stackcoloring` prints the slots and the merges, "Merging #0 and slots #9 together").

`COccluder::ProcessOneOccluder` (`occlusion.cpp`): the DWARF lists `Pos`, `VecX`, `VecY`, `VecZ` on line 644 and
the original's frame has `VecX` highest, then `VecY`, then `Pos`; `CVector VecX, VecY, VecZ, Pos;` gives that frame
(`dwcmp.py --frame`), `Pos, VecX, VecY, VecZ` doesn't.
