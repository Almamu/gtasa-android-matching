# One arm written in the other operand order stays out of the tail sink

Family: 4.6

**Symptom:** a variable's location list lacks a constant range the original has (`tools/dwcmp.py --loclists`: the
original `=13 d0 =3.75`, ours `=13 d0`), and the arms of an if/else chain that each compute `base + k * v` share one
multiply in ours, with a `phi` of the constants, where the original keeps one arm's multiply in that arm (other
registers) and shares only the rest. In ours SimplifyCFG's `SinkCommonCodeFromPredecessors` sank the whole tail of all
the arms, which empties the constant arm: its `dbg.value` goes with the block, hence the missing range.

**Try:** the other operand order in the arm that stays apart (`k * v + base` against the others' `base + k * v`): the
lockstep sink then stops at that arm's `fadd`, and the backend's tail merge shares the remaining arms' multiplies as in
the original. Which arm, from the add's operand registers (the original's first operand is that arm's base and the
others' product). `CCamera::CamControl` (#122), the ped garage camera: `TheCamPosition = CamDistanceAwayForGarage *
DoorFront + CenterOfGarage` in the zone arm only; the location list and the inlined `operator*` calls then match.
