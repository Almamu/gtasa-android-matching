**Symptom:** a loop that smooths an array in place (`cur = (prev + next) * 0.5f`) keeps the previous element's new
value in a register in the original (loaded once before the loop), where ours reloads it every iteration.

**Try:** compute every element's address the same way, as a byte offset from the same base
(`&pRecording[IndexInArray]`, `&pRecording[IndexInArray + sizeof(...)]`), not as `pOldState + 1`. GVN then sees that
this iteration's previous element is the last iteration's current one and forwards the store
(`CVehicleRecording::SmoothRecording`).
