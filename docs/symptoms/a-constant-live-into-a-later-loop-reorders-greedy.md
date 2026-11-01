# The callee-saved S registers in another pattern: a constant that lives into a later loop

Family: 4.9

**Symptom:** a function with several loops has the original's instructions but its long-lived floats in other
callee-saved S registers (here a hoisted `0.125` in `s16` where the original has the tap coordinates in `s16`/`s18`
and `0.125` in `s24`), which pushes a `{1.0, undef}` D register or a loop constant out and costs a few bytes.

**Try:** check every later use of the constant against the original. Greedy allocates the biggest live ranges
first, and a constant that a later loop uses too (after MachineCSE) lives longer than the values defined next to it,
so it jumps ahead in the queue. In `CPlayerPed::HandleTapToTarget` the vehicle loop passes
`RsGlobal.screenHeight * 0.04f` to `GetTouchDistance`, not `* 0.125f` as the object loop does (the original's
`vmul` there uses the register holding 0.04); the wrong constant kept 0.125 live to the end of the function. A
logic slip that funcdiff can't show: compare each `vmul`'s register with what the original loaded into it.
