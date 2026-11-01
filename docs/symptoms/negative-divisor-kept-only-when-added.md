# A negative literal in the pool where ours has the positive one: `x + y / -C`, not `x - y / -C`

Family: 4.6

**Symptom:** same instructions, but one literal-pool constant has the opposite sign (the original's `-640.0`,
ours `640.0`), and the instruction using the quotient is a `vadd` where the draft wrote a subtraction.

**Cause:** instcombine folds `x - y / -C` into `x + y / C` (and keeps `x + y / -C` as it is), so the pool's sign
says which operator the source had. The two aren't the same value: the draft's sign was a logic slip.

**Try:** `CRadar::DrawEntityBlip` (#59): the searchlight's inner ring is `new_rad + RsGlobal.screenWidth / -640.0f`
(one 640th of the width smaller), the `vadd` at the `+`'s column.
