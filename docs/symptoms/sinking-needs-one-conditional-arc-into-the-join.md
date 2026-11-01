# Two arms' common tail isn't sunk while the join has several conditional arcs

Family: 4.2

**Symptom:** two `if` arms end with the same expression except for a constant (`fFallImpulse *= 1.0f - skill * 0.5f`
and `* 0.6f`). The original computes it once after the arms (one call, the constant from a phi, `vsub` kept) while
ours sinks only the call, or nothing, and InstCombine rewrites each arm to `skill * -k + 1.0f`.

**Try:** count the join's conditional predecessors in `-print-after-all` (the dump after JumpThreading and the
SimplifyCFG after it): `SinkThenElseCodeToEnd` (r300080 `SimplifyCFG.cpp`) gives up when there's more than one.
Arcs that skip the arms because a pointer is null (`if (pDriver) ...`) disappear only if JumpThreading can thread
them over the next test of the same pointer, and it can't once SimplifyCFG has merged that test with its neighbour
into one branch (`pDriver && fFallImpulse > 10.0f`). In `CBike::DamageKnockOffRider` (Bike.cpp) line 710's columns
gave the order `pDriver && GetPedState()==PED_DRIVING && fFallImpulse > 10.0f`; with it the no-driver arcs go
straight to the `return false`, as in the original, and both skill scalings sink into one.
