# A global loaded in each branch before a merged tail

Family: 4.3

**Symptom:** each of two branches loads the same global's GOT address (`ldr r0, [pc]; add r0, pc; ldr r0, [r0]`) and
jumps into shared code with line 0 in the line table; ours loads it once in the code after the `if`/`else`, with the
branches' results merged in a phi (operands of the following multiply also swap).

**Try:** repeat the computation and its `return`s in each branch (the compiler tail-merges the identical
instructions, leaving each branch's earlier load behind): `CObject::SpecialEntityCalcCollisionSteps`, where the lamp
post and default branches each end with `fStepDistSqr = CTimer::GetTimeStep() * (CTimer::GetTimeStep() * ...);
if (fStepDistSqr < 0.09f) return 1; return CMaths::Ceil(...)`.
