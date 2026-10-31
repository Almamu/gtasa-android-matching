# Constant cases share one multiply only without a default before the test

Family: 4.6

**Symptom:** the original picks a constant in each branch (`0.01`, `0.002`, ...) and multiplies by the time step once,
in a block the constant cases jump to (the case that assigns something else skips it); ours multiplies
`0.01f * CTimer::GetTimeStep()` before the branches and again in each, and its blocks get tail-duplicated (24 more
bytes, one more callee-saved register in the early returns).

**Try:** drop the default assignment before the `if` and give the chain `else` branches with the default instead
(`if (vehicle) { if (DIE) x = 0.002f*ts; else if (...) ...; else x = 0.01f*ts; } else x = 0.01f*ts;`): the
multiplies are then all in predecessors of the join, and SimplifyCFG sinks them into one. The line numbers confirm
it: in `CPed::UpdatePosition` (Ped.cpp) the two `else` branches put the next `else if` at the original's line 2594.
