# A bool flag's branch is threaded unless the source tests a pointer first

Family: 4.2

**Symptom:** the original computes a flag as a select (`cmp r0, #0; itte ne; ...; moveq r0, #1`) and branches on it
with `cmp r0, #1`; ours threads the flag's phi into the branches that set it (a `cbz` straight to the next test, the
bit test branching past it) and comes out 8 bytes short. The flag's compare has a column of its own on the `if` line
while the next test's branch carries the condition's start (`CPed::Render`'s `bRenderWeapon`, 7853:20 and 7853:5).

**Try:** put the other operand first: `if(m_pWeaponClump && bRenderWeapon == TRUE && ...)`. SimplifyCFG folds the
two cheap tests into an `and` (its location is the `&&`'s, which is the column the compare shows), codegen splits it
back with the flag's compare first, and the phi is never a branch condition of its own, so nothing threads it.
