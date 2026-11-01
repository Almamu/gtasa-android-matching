# Tail-recursion loop shows which arguments the calls pass

Family: 4.5

**Symptom:** a function whose recursive calls end it (tail-call elimination turns them into a loop back to the entry)
is tens of bytes short, with products of some arguments hoisted out of the inner loop in ours but computed in the loop
body in the original (or the reverse). The loop's phis are the arguments each tail call passes: an argument the call
passes unchanged is invariant along that back edge, so LICM hoists what is computed from it.

**Try:** read what each back edge of the original carries into the loop header (which registers or stack slots it
copies to which argument), and compare with the source's tail call. `CWaterLevel::RenderFlatWaterRectangle` (84 bytes
short) matched once its Y split's second call passed `P2` as the third corner, as the original's back edge does
(`..., Interpolate(P1, P3), Interpolate(P2, P4), P2, P4)`, not `P3`): a slip in the original game kept as it is.
