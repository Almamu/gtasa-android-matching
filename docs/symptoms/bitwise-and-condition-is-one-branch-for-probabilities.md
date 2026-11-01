# Same branches, other registers: the condition was one IR branch (bitwise `&`), not an `&&` chain

Family: 4.2

**Symptom:** a test of three compares (`cmp; beq; cmp; it ne; cmpne; beq`) is byte-identical, but registers in a
loop nested under it differ (a pointer in r6 against the original's r8, its wide encodings the size gap). The
regalloc trace shows an eviction deciding between two long-lived values by spill weight, and giving the `if`'s
branches `!prof` weights in IR surgery (`profcombo`-style: one branch at a time) matches only when one of the
test's two IR branches is strongly biased and the other stays 50/50: the original's body has a ~50% probability,
an `&&` chain's two branches give 25%. The whole condition has one column (`if (`'s condition start) in the line
table, the later compares line 0.

**Try:** the condition with bitwise operators on the compares, `if ((a != b) & (b != c) & (c != a))` (or
`!((a == b) | ...)`): it reaches isel as one branch (BPI: 50%), which SelectionDAG splits into the same branches,
last operand first (order the terms so the split gives the original's compare order). `_rpTriStripMeshCreate`
(bameshop.cpp)'s degenerate-triangle test matched this way; it also fixed the frequency of the edge search loop below
it, which decided `testEdge`'s register.
