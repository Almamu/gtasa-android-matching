**Symptom:** a loop that stops early on some condition comes out with its addresses strength-reduced into a pointer
and the previous iteration's values kept in registers, where the original recomputes each address from the index
every iteration and loads both elements again; on the stop condition the original sets the index to a value
(`movs r0, #0`) and falls through to the latch, where ours branches straight out.

**Try:** end the loop by assigning the counter instead of `break`: `else Point = 0;` in a `for (Point = 31; Point >
FixedAtNode + 1; Point--)` loop (`CRope::UpdateWeightInRope`, 836 to 868 bytes and a match).
