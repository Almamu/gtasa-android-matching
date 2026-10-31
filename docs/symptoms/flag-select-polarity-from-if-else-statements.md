# Flag-selected factors with the other polarity: if/else statements

Family: 4.2

**Symptom:** `x *= (flags & 2) ? a : b;` compiles to `vmov s0, b; it ne; vmovne s0, a` where the original has `vmov
s0, a; it eq; vmoveq s0, b` (or the same with selected addresses), and negating the test doesn't help; often with
other register differences in the loop.

**Try:** two statements, `if (flags & 2) x *= a; else x *= b;`. The line table says so when the select, the multiply
and the store all sit on the `if(` line's column (SimplifyCFG merges the two arms). In
`CAEAudioHardware::RescaleChannelVolumes` all three flag selects and the second loop's `-=` (on line 0 there) wanted
that form; with them, and the loop-invariant clamp written as an `if` (so it stays hoisted rather than being pulled
into the select by instcombine), the function matched. Scoring every combination of forms with a script (128
variants, `tools/idiff.py`'s differing-line count) found it in one pass.
