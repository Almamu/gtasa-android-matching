# Two GOT loads in swapped order pass funcdiff

Family: 4.6

**Symptom:** `funcdiff` and `make diff` say a function matches, but the relinked library differs in a few words of its
literal pool, swapped in pairs: two `ldr rN, [pc, #...]`/`add rN, pc` GOT loads (a global and `ScriptParams`, say)
come out in the opposite order. funcdiff ignores relocated words, so only the whole-file compare sees it.

**Try:** the operand order of the expression that uses both, even when the arithmetic instruction already matches.
`CRunningScript::ProcessCommands100To199` (cases 120, 121, 128, 129) matched in funcdiff with
`CTimer::GetTimeStep() * *(float *)&ScriptParams[0]` and loaded `ScriptParams` first; written
`*(float *)&ScriptParams[0] * CTimer::GetTimeStep()`, the loads (and the vmul) come out as in the original. When
`make` differs only in a function's literal pool, `tools/anno.py ... --obj build/cc/<unit>.o` shows the pool's
symbols side by side with the original's.
