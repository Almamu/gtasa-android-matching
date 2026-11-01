# A bool local first in each `&&` group keeps the group's tests as separate branches

Family: 4.2

**Symptom:** in an `(A && B && b) || (C && D && !b && R)` condition on a bool local `b` assigned in an if/else, ours
merges the second group's compares into `it ge; movge`/`orrs` and one branch, and the rand test after it is a `tst`;
the original branches on each compare, tests `b` as `eor r0, r0, #1; cmp r0, #1; bne`, and the last test as
`and r0, #2; cmp r0, #1; bhi` with the `if`'s first column.

**Try:** put the bool first in each group: `(bOnScreen && Dist > MinRad && Dist < MaxRad * 2.0f) || (!bOnScreen &&
Dist > MinRadClose && Dist < MaxRadClose && (CGeneral::GetRandomNumber() & 3) < 2)` (the line table's columns put
the first `&&` of each group right after a 9-character operand). `CPathFind::GeneratePedCreationCoors`: with the bool
last, the `or i1` chain SimplifyCFG builds has the bool's phi (another block) as an operand, so
`SelectionDAGBuilder::FindMergedConditions` won't split it (`InBlock` fails: seen in ours' IR) and the chain is lowered
as values; with `!b` first its `xor` likely lives in the chain's block (not checked in the IR), the chain splits into one branch per leaf, and the `xor` leaf is the
`setcc (xor b, 1), 1, ne` above. `(x & 3) < 2` (or `<= 1`) is what gives `and #2; cmp #1; bhi` (the DAG narrows the
mask); `(x & 2) < 2` and `(x & 2) == 0` give `tst`. The two range compares come out in the reverse of the source
order.
