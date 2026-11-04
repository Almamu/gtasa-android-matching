# An index equal to a loop invariant only through the guard orders LICM's hoists

Family: 4.5

**Symptom:** arm64, a loop body guarded by `if (a == b)` (`b` loop-invariant): two hoisted preheader instructions come
out swapped (`add w23, w25, w23` after `mov w26, w25` in ours, before it in the original), same registers, one
row of line 0. Moving the `add` above the `zext` in the optimised IR (and compiling with `-disable-llvm-passes`)
matches.

**Try:** index with the guard's other side. `CTrafficLights::DisplayActualLight` indexes the colour tables with
`ThisLight` inside `if (ThisLight == LightState)`: the first LICM can't hoist `zext ThisLight` (a loop phi), hoists
`LightState + BrightLightBase` first, and GVN's `propagateEquality` only later turns the index into `LightState`,
which the second LICM hoists after it. The line table's columns fit `ThisLight`'s length (one column shorter than
`LightState` on each colour argument).
