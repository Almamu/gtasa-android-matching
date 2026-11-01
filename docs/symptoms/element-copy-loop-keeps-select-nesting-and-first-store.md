# A two-element copy written as a loop: the select's nesting and a store that survives DSE

Family: 4.3

**Symptom:** after a copy of two adjacent ints (`ldrd` from the source, then two `str`), a conditional reset of the
second element (`if (fGas < 0.0f && m_aState[1] == X) m_aState[1] = Y;`) becomes a select whose tests nest the
other way round in ours (`select(state, select(gas, ...))` against the original's gas outer, state inner), and the
original stores the second element twice (the copy, then the select) where ours stores it once. Swapped operands,
nested ifs and a `memcpy` (no speculation at all then) don't give it; the line table puts both copy stores on one
line and one column.

**Try:** the copy as a loop, `for (i = 0; i < 2; i++) m_aWheelState[i] = WheelState[i];` (one line in the
original). The loop is only unrolled after Reassociate, so the test still loads the element from memory: the `&&`
isn't folded into an `and` before Reassociate could reorder it by rank, GVN forwards the stored value afterwards, and
the late SimplifyCFG builds `and(gas, state)` and speculates the store into a select after DSE has run, so the copy's
store stays. Ours had two statements: EarlyCSE forwarded the store early, Reassociate put the earlier-ranked
state compare first and DSE dropped the copy's store. `CBike::ProcessControl` (line 3013).
