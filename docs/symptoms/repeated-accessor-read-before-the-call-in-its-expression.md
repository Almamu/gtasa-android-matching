# A value read once, before a call, though the source reads it twice

Family: 4.9

**Symptom:** the original reads a global (an accessor's field) once, tests it, and uses the same register after a
call that could change it (`AllocateMatrix` inside an inlined `GetMatrix()`), so the draft keeps the value in a
local read at the top, against the DWARF (which declares the local later, in a block).

**Try:** the second read written as the accessor again, as the *left* operand of the expression whose right operand
makes the call: clang evaluates left to right, so the second read comes before the call and GVN merges it with the
first. The line table's columns show it: in `CShadows::StoreShadowForPole` (#566) line 1463's conversion is at
column 20 and its first `*` at 56, exactly `CTimeCycle::GetPoleShadowStrength()` (35 characters) before the `*`:
`ShadowStrength = CTimeCycle::GetPoleShadowStrength() * (pPole->GetMatrix().GetUp().z - 0.5f) * 2.0f;`, with the
locals declared in a block after the `if (CTimeCycle::GetPoleShadowStrength() == 0) return;` test. The second
inlined copy left no instructions, so the DWARF has only the first.
