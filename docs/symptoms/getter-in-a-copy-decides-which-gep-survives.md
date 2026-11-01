# A getter in a copy decides which address computation survives

Family: 4.9

**Symptom:** the original computes `&obj->member` late (`add r6, r5, #0x48` with the getter's header line, e.g.
`Physical.h:169`, in the DWARF's inline at a later statement), ours computes it once early and keeps it in a
callee-saved register (`r8`) until a late struct copy uses it; the bytes may already have the right size.

**Try:** spell every use of the member the way the DWARF has it: `CVector v = pPed->GetMoveSpeed();` at the start,
`GetMoveSpeed()` in the expression the DWARF's inline sits on, and the copy `m_vecOldSpeed = pPed->GetMoveSpeed()`
(`CTaskSimpleJetPack::ProcessThrust`). The first CVector-typed address of the member in program order is the one
CSE keeps, with its debug location, and where it is defined decides when it's materialised.
