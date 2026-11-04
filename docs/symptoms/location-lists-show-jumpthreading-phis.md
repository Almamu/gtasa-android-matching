# Constant-only location lists for values that a chain reassigns: the phis are JumpThreading's

Family: 4.9

**Symptom:** locals set to constants at their declarations and reassigned in each arm of an if/else-if chain
(`fCentreWidth`, `fDiveChance`, ... in `CEventHandler::ComputeVehiclePotentialCollisionResponse`, #995) have one
location-list entry each in the original, the initial constant from the declaration to the function's end, while
ours (`tools/dwcmp.py --loclists`) adds a register entry after the chain's join. The code may match or be a register
rotation away.

**Mechanism:** mem2reg gives each phi it creates a `dbg.value`, so values promoted by SROA show register entries
after the join. Phis that JumpThreading's SSAUpdater builds have none (and come in the reverse of mem2reg's order,
see `or-in-a-threaded-test-reverses-the-join-phis.md`). So the original's join was threaded: a test right after the
chain whose result each arm's constants decide. In #995 the chain ended in `else { return; }`; replacing it with no
`else` and `if (fCentreWidth < 0.0f) return;` after the chain (-100 is the initial value, a sentinel) gives the
original's location lists exactly, leaves no line rows for the test (the original has none in those lines either)
and keeps the code identical on armv7 and arm64.

**Try:** when a reassigned local's location list in the original stops at its initial constant, look for a sentinel
initial value and move the chain's early exit into a test of it after the chain.
