# Tests of one value in consecutive ifs folded into one switch

Family: 4.2

**Symptom:** an `if (x != A && x != B)` followed by `if (x == A) ... if (x == B) ...` (same parameter) comes out in
ours as one switch-like dispatch at the first `if` (its `-2`/`0` edges go straight to the later bodies, and the body
between them jumps past the later tests), so ours is shorter. The original tests the value at the first `if`, then
again at each later one (`adds r1, r5, #2; beq` to a `cbnz r1` that re-tests it). `-mllvm -print-after-all` shows the
fold in SimplifyCFG (`FoldValueComparisonIntoPredecessors`: a block that is only `icmp x, C; br` merges into a
predecessor that compares the same value); nothing in the order or form of plain compares stops it.

**Try:** a truth test written the same way in two places (`if (x && x != -2)` ... `else if (!x)`): EarlyCSE makes
them one compare with two uses, which isn't a foldable value comparison, so the first `if` becomes an `or` and the
later tests stay. The line table's column for the first `&&` (right after the variable's name) pointed at
`x && ...`. `CMenuManager::SwitchToNewScreen` (it also needed the second test as `else if`, so the `-2` body skips
it as in the original).
