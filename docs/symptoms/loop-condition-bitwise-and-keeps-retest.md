# A loop's `A && B` condition: the original re-tests A after each step

Family: 4.5

**Symptom:** a `while (p != end && p->next != end)` walk where the original re-tests `p != end` after every step,
although `p` was just loaded from `p->next`, which the previous iteration already compared with `end`; its guard is
one if-converted block (`itt ne; ldrne; cmpne`). Ours drops the redundant test (and puts the guard's first compare
in its own block), so it comes out a few bytes shorter. `while`, `for`, `do`/`while` with a guard, `break`s and
`continue`s all give ours.

**Try:** join the two comparisons with a bitwise `&`: `while ((p != end) & (p->next != end))`. Clang then evaluates
both before branching, and doesn't prove the first one redundant. `CMemoryHeap::GetSizeOfHoles`
(`src/Code/Animation/MemoryHeap.cpp`) matched this way; the line table can't tell (the whole condition is one line).
Reading `p->next` when `p == end` is fine there, since `end` is a sentinel block with a next field.
