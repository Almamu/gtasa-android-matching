# An inlined copy stores to two globals in the other order

Family: 4.3

**Symptom:** a helper's out-of-line copy matches, but where it's inlined the stores to two globals come in the other
order (same instructions, the literal pool's GOT entries swapped; only `make`'s whole-file compare sees it).
Swapping the two statements fixes the inlined copy and breaks the out-of-line one.

**Try:** the stores were merged from both arms of an `if` (sunk into the join block), and the order of everything
in the arms decides how both copies schedule. In `CCamera::CameraVehicleModeSpecialCases`, `bCamCollideWithVehicles
= true;` before the `if` gave line 12335 to its store in `LookBehind`'s inlined copy, where the original has line 0
(a merge: the statement is in both arms). With it first in each arm and `relVelCamCollisionVehiclesSqr` before
`bCamCollideWithPeds`/`Objects`, both copies matched. Try the statement orders in a scratch loop and check every copy
(`tools/anno.py ... --obj` shows which global each literal is).
