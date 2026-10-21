**Symptom:** a `bool` function made of early `return false`/`return true` checks keeps its result in a callee-saved
register (`movs r5, #0` / `moveq r5, #1`, `mov r0, r5`) with one exit, while the original returns each constant
directly (`movs r0, #0; pop`) and the last check branches to the shared `return true`.

**Try:** nest the last checks under the condition that returned `true` early, with `return true` once at the end:
`if (CharCreatedBy != MISSION_CHAR) { if (A || B) return false; } return true;` (`CPed::PedIsReadyForConversation`).
`return !A && !B;` doesn't help; `if (!A && !B) return true; return false;` also matches.
