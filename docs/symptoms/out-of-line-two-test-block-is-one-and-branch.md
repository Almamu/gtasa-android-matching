# An out-of-line `cmp; itt eq; ldrbeq; cmpeq` block with every instruction at one column: one IR branch on an `and`

Family: 4.2

**Symptom:** the original tests the first term of `A == 0 && B == 0 && p->n == 0` on its own and branches to an
out-of-line block `cmp B, #0; itt eq; ldrbeq r, [p, #n]; cmpeq r, #0; beq ret; b back`, where every instruction,
the load included, has the same line-table column; ours merges A and B into `orrs` (SimplifyCFG's
FoldBranchToCommonDest) and leaves the load at its member's column.

**Try:** that block is what SelectionDAGBuilder makes of a single IR `br` on `and (B == 0), (p->n == 0)`: it splits the
`and` into two branches with the `br`'s location, the load is recreated with that location too, MachineSink moves it
under the first test and if-conversion predicates it. IR surgery (split the `or` into a branch on A and a branch on
`and(B, L)`) reproduces the original's block exactly, and so does the spelling `A == 0 && (B == 0 & p->n == 0)`; the
`and` can't come from FoldBranchToCommonDest (the load isn't safe to speculate). In `CCollision::ProcessColModels`
(line 6152) neither the `&` spelling's columns (the branch takes the condition's start) nor its bytes fit the rest of
the function, so the source shape is still open (unconfirmed: something that makes B and L one condition with the
location of an `&&` at column 58).
