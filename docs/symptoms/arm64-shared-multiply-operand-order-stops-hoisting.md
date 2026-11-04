# The operand order of a product written in both branches decides what SimplifyCFG hoists

Family: 4.6

**Symptom:** arm64, `if (c) x += A * B; else x -= A * B;` (A a call's result): the original calls and loads before
the test and fuses each arm into `fmadd`/`fmsub`, with one more callee-saved FP register (`d12`) saved; ours keeps
the call in each arm and is ~90 bytes shorter.

**Try:** swap the product's operands so the `fmul`s of the two arms differ in IR: with `A * B` written the same way
in both arms SimplifyCFG hoists the call, the loads *and* the `fmul`, which can't fuse with the arm's add across
blocks. `CCarCtrl::SteerAICarWithPhysics_OnlyMission`: `FindPlayerVehicle(-1, false)->GetMatrix().GetRight().x *
(PlayerCarWidth + OurCarWidth - 0.2f)` matched (the columns put the member load before the sum). The same function's
`RamCoors.x += FindPlayerSpeed(-1).x * (DotPr * -0.02f)`: the call before the constant's load, from 7136:39/51.
