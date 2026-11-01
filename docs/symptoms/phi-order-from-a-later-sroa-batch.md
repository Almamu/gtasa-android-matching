# One local's phi comes first: promoted in a later SROA batch

Family: 4.9

**Symptom:** a few floats assigned constants in each arm of an `if`/`else if` swap registers with other values
(`vcvt s0, s0` / `vabs s2` against ours `vcvt s2, s0` / `vabs s0`): the greedy allocator assigns the longest global
ranges first, and the arms' constant loads come in the reverse of the join block's phi order, so the phi order
decides which range is longer. Reordering the phis in the `-emit-llvm` IR (compiled with `-disable-llvm-passes`)
matches with one local's phi *first*, an order `tools/m2rorder.py --search` can't produce from the first SROA batch.

**Try:** a local passed by reference (or pointer) to a function that is inlined later isn't promoted in the first
SROA run; it is promoted after inlining, and its phis go in front of the first batch's. In
`CEventHandler::ComputeVehiclePotentialCollisionResponse` (#116), `fDiveChance` passed to any `const float &` inline
gives the original's order; the original's function is unknown (an inlined call that leaves no instructions leaves
no DWARF), so the draft's helper is a FAKEMATCH.
