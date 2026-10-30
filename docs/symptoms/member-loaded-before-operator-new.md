# Member loaded before operator new

Family: 4.4

**Symptom:** a member used for a constructor's argument (`ldr r5, [r5, #0x1c]`) is loaded before the call to
`CTask::operator new` in the original, and only tested after it (`cmp r5, #2; ite eq; moveq r1, ...; movne r1, ...`);
ours loads it after `operator new`, as C++ evaluates `new T(args)`.

**Try:** an `if`/`else` with one `new` per arm (`if (m_iPedHitDir == 2) p = new T(A, ...); else p = new T(B, ...);`):
the arms are merged into one call with a select, and the load stays where the branch was.
`CTaskComplexReactToAttack::CreateSubTask` (`CTaskComplexFallAndGetUp`).
