# A value computed before a test, used in one arm, sinks into it

Family: 4.3

**Symptom:** the original computes something (a dot product, a distance) only in one arm of an `if`, but the loads
it needs (a matrix pointer, `GetPosition()`'s select) sit before the test, and the float arithmetic isn't
vectorised. Ours, with the computation written inside the arm, loads everything there and SLP-vectorises two of the
three products (`vsub.f32 d16, ...`, `vmul.f32 d3, ...`), and the function is a few bytes off.

**Try:** declare the local with its value before the test and reassign it in the arms: InstCombine sinks the
arithmetic into the one arm that uses it, while the address computations stay where they were.
`CTaskComplexGoToPointAndStandStill::CreateSubTask` (TaskGoTo.cpp) matched as
`float fDist = DotProduct(m_vTarget - pPed->GetPosition(), pPed->m_pMat->GetForward()); if (vel.y < 0.01f) fDist =
8.0f; else { if (fDist > 0.01f) { ... } else fDist = 16.0f; }` (the DWARF's only local in the block is `fDist`).
