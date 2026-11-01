# MIN macro's ternary keeps an if/else's arms apart (tail-merged at machine level)

Family: 4.4

**Symptom:** an `if (...) x = A; else x = B;` whose arms compute the same long expression with different constants
comes out in ours as two `it`/`vmov` selects of the constants and one copy of the expression; the original keeps a
real branch, each arm with its own part (`vmul` by its constant), and the rest shared from a block that starts with a
line-0 instruction (the `vadd`) and whose multiplies have no line at all. `tools/dwcmp.py` lists `CMaths::Min` as an
inlined call only ours has.

**Try:** the macro instead of the inline function: `MIN(m_vecMoveSpeed.Magnitude(), 0.1f)`, not
`CMaths::Min(...)`. The macro's `?:` with a call in one arm is a branch in clang's IR, so neither the pre-inline
SimplifyCFG's sinking nor its if-conversion touches the arms (the `-print-after-all` trace shows both arms whole up to
instruction selection); BranchFolder then tail-merges the identical machine code from the `vadd` on (its merged
location is null, hence line 0 and the unlocated multiplies), and a third arm joins at the `vsqrt`. Reassociate's
operand order also follows (the arms' own blocks rank the loads differently from one merged block).
`CBmx::ProcessAI`'s lean forces (2848 to 2836 bytes, matching).
