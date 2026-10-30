# Return constants in a callee-saved register

Family: 4.2

**Symptom:** ours sets the return value in a callee-saved register on each path (`movs r4, #0; b`, `movs r4, #1`)
and returns through one epilogue (`mov r0, r4`); the original has two return blocks, each `movs r0, #N` (line 0)
before its own epilogue, and paths branch to the one with the right constant. A few bytes apart.

**Try:** move the returns between branches until each constant has its own: `CTaskSimpleDoHandSignal::ProcessPed`
matched with the not-initialised branch falling through to a final `return false`, `return true` in its `else if`,
and the initialised branch as `if (pTask) { if (type != X) return true; } else return true;`. Returning `false`
inside the `if (pTask)` (with `return true` after it) and a `bool` result variable both kept the register. The
columns (`if(!m_initialised)` at one tab, `if (pTask)` at two, the type test at three) gave the nesting.
