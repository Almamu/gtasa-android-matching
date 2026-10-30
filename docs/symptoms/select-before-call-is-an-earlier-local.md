# Select before a call is an earlier local

Family: 4.9

**Symptom:** the original computes a select (`it eq; moveq r2, #2; movne r2, #10` or similar) before a call whose
result it doesn't need, and passes it to a later call; ours computes it after the first call, where the ternary is
written as an argument.

**Try:** the DWARF's locals: the value is a local declared in an earlier statement
(`uint8 nFrames = iPriority == ABORT_PRIORITY_URGENT ? 2 : 10;`, `CTaskSimpleGunControl::MakeAbortable`).
