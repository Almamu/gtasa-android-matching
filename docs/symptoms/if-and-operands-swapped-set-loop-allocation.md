# An `if`'s `&&` operands written the other way round set register allocation in the loop

Family: 4.2

**Symptom:** An `if (A && B)` in a loop body has the original's code: A is tested first, then B's load and test.
But two hoisted float constants or locals, or two spill slots, swap registers across the whole loop (idiff 0.97,
`!` lines only). In the original's line table, B's load and test are at the condition's start column. Ours gives
B's load a column of its own. `__builtin_expect` on the condition makes the floats match, which shows that the
difference comes from branch weights.

**Try:** Write the operands in the other order, `if (B && A)`. LLVM still tests A first because A is cheap and B's
load can be speculated, so the instructions stay the same. B's load and test move to the condition's start column,
as in the original, and the branch probabilities, and with them the spill weights, become the original's. In
`CPlane::ProcessFlyingCarStuff` (#1236), `if (m_aCarNodes[nComp] && nDamageLevel > 0)` fixed three things in one
change: fDamageRatio in s19, the hoisted -0.2 in s22 and the TheCamera/m_nStatus spill slots. The original also has
A's compare at the start column, where ours has it at the `&&` column; that row is unexplained. Look for this by
running a scripted loop of `tools/cc-debug.sh` compiles over each `&&` in the loop. See also
`while-and-operand-order-sets-loop-frequency.md` for the `while` form.
