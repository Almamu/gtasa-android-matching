**Symptom:** the same size, but one branch out of an `x == 4 || x == 2` test (both compiled as `cmp #4; it ne; cmpne
#2; bne`) lands somewhere else: in ours on an unrelated `return false` block, in the original on a later test of the
same value (`cmp r0, #2`) that clang left alone. Ours threaded the jump through that later test.

**Try:** swap the `||` operands. In `CTaskSimpleDuck::ProcessPed`, `m_nDuckControlType == DUCK_TASK_CONTROLLED ||
m_nDuckControlType == DUCK_SCRIPT_CONTROLLED` (the compare order stays 4, then 2) kept the original's target; the
other order, nested `if`s, a `switch` and a negated form all threaded. The later test is `if (m_nDuckControlType ==
DUCK_TASK_CONTROLLED)`, so the operand matching it has to come first.
