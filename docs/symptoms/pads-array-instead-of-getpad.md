# Pad read through the Pads array

Family: 4.4

**Symptom:** the original loads `Pads` from the GOT and calls a `CPad` method on it directly (`ldr r0, [pc, ...];
add r0, pc; ldr r0, [r0]; blx _ZN4CPad...`), where ours calls `CPad::GetPad(0)` first (`movs r0, #0; bl GetPad`).
`GetPad` is defined out of line, so it can't be inlined away.

**Try:** `Pads[0].ConversationYesJustDown()` (the array is `extern CPad Pads[]` in `Core/Pad.h`). Calls in the same
function can mix both: `CTaskComplexProstituteSolicit::ControlSubTask` reads its buttons through `Pads[0]` and
starts the shake through `CPad::GetPad(0)->StartShake`.
