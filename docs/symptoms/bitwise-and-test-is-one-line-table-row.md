# A two-test condition is one line-table row at the condition's start

Family: 4.11

**Symptom:** the original's `if` line is a single row at the condition's first column for the whole test: the first
compare, the second operand's (predicated) load and its compare, and the branch (`cmp r4, #0; itt ne; ldrne;
addsne; beq`, all at 6368:5). An `&&` can't give that: clang emits the left side's branch at the `&&`'s column, so
`a && b` has a row at the operator whichever side the DAG tests first.

**Try:** a bitwise `&` of the two compares, written without brackets so the left operand starts the condition
(`if (m_iProgress2 != -1 & p != NULL)`): the `and i1` branch keeps the condition's location, the DAG splits it with
the pointer test first, and the left operand's load starts at the condition's column. Brackets around the left
compare move the load one column and add a row. `a ? b : false` gives the same code and rows.
`CTaskComplexUseSequence::CreateFirstSubTask` (#1000): `p && m_iProgress2 != -1` was 88 bytes (Value Propagation
folds p's failing edge to a separate `return NULL`), the old FAKEMATCH `m_iProgress2 != -1 && p` matched but had its
p compare at the `&&`'s column; arm64 matches every form.
