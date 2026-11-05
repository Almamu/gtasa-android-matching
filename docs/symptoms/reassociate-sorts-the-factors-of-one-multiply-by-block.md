# Two factors of a multiply swapped, and swapping them in the source doesn't help

Family: 4.6

**Symptom:** `vmul s6, s0, s4` against `vmul s6, s4, s0` (or `fmul`), both operands instructions, and writing them the
other way round changes nothing or breaks the scheduling (the operands' columns stay where they were).

**Try:** Reassociate sorts the operands of every commutative instruction, also without fast-math: lower rank first, and
a value's rank comes from its block and the memory-dependent instructions before it. So the order says which blocks the
two factors were in when Reassociate ran: move the code, not the factors. `Process_1rstPersonPedOnPC` on armv7: its
`(K * (FOV / 80.0f))` goes first when the whole arm is one block; with a second, unthreaded test the stick term comes
from an earlier block and goes first. Print `Reassociate expressions` with `-mllvm -print-after-all
-mllvm -filter-print-funcs=MANGLED` to see the blocks.
