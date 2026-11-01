# A member's address kept in a stack slot: the first test reads that member before the other operand

Family: 4.8

**Symptom:** the original computes a bitfield word's address once (`addw r1, rPed, #0x484; str r1, [sp, #0x50]`)
at a join and every later flag test reloads it from the stack (`ldr r0, [sp, #0x50]; ldrb r0, [r0]`); the first
test is a whole-word `ldr` plus `ands #1`, if-converted after another compare. Ours folds the offset into each
`ldrb rX, [rPed, #0x484]`, so the frame and every spill after it differ.

**Try:** put the flag test first in that `&&`: `if (!pPed->GetIsStanding() && TheCamera.m_nPedZoom == ZOOM_THREE)`
instead of the zoom test first. The other operand is a load from a global, safe to speculate, so the code still
tests the zoom first, but the flags' address is now computed in the block that dominates the later tests and kept
(CodeGenPrepare sinks a copy into the first load, MachineSink moves the rest to the join). The column says so: the
zoom compare carries the `&&`'s column (29), which only fits a 22-character first operand.
`CCam::Process_FollowPed_SA`: 8384 to 8348 bytes (original 8304), idiff 0.799 to 0.841.
