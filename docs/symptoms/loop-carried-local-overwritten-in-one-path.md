# A function-scope local's register overwritten in one path

Family: 4.9

**Symptom:** A local declared at function scope and read before it's assigned in a later iteration of a loop (so its
value is loop-carried) sits in one register (`s16`); in one branch of the original that register ends up holding a
later result (a force), and ours keeps the local in its own register with extra `vmov`s, swapped registers and a
reordered multiply around it.

**Try:** The value at the loop latch must be the local's, so that branch's statements assign the local, not the
block's own variable: in `CWorld::TriggerExplosionSectorList` the vehicle path's force (`Min(mass / STD_MASS, 1) *
fImpulseMagnitude * LocalStrength`, the drag clamp and `vecForce *= ...`) is written to `LocalStrength`, while the
ped and object paths use the block's `fForce`.
