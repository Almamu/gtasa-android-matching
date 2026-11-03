# A store to a local before a load through a pointer that can't alias it

Family: 4.11

**Symptom:** after `if (m->GetUp().z > 0) v += m->GetUp();` (`v` a local whose address escapes, `m` a loaded
pointer), ours stores `v.x` before loading `up.y`; the original loads both up components before any store, with the
same instructions. The DAG keeps a chain from the store to the load (no AA in codegen), and the IR order can't be
changed without contradicting the line table (the loads sit at `Vector.h`'s `x += v.x` / `y += v.y` columns).

**Try:** the test written with another access path to the same field (`m->zz` instead of `m->GetUp().z`; the line
table's columns tell: the load 12 columns after the condition's start is `GetMatrix().zz`). With the same path,
GVN/EarlyCSE merges the if-block's `GetUp()` GEP into the test block's, CodeGenPrepare then sinks the address into
the if-block as a non-`inbounds` `sunkaddr` GEP, and BasicAA (`isGEPBaseAtNegativeOffset` needs `inbounds`) can't
tell it from the local. With its own GEP in the block, ARM's pre-RA load/store optimiser (which does use AA) moves the
`up.y` load up next to `up.x`, past the store. `CBoat::BlowUpCar` (#1237).
