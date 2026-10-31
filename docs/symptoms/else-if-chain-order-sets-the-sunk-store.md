# Else-if chain on one value: the test written first

Family: 4.1

**Symptom:** the original has one store at line 0 that several branches jump to (stores from different lines,
sunk and merged), while the draft keeps one branch's store predicated (`strbeq`) and is a few bytes longer; or it
needs a flag local the DWARF doesn't have (`bool bSet`, then one store) to match.

**Try:** SimplifyCFG turns an `if (x == A) ... else if (x == B) ...` chain into a switch, which keeps the first
test's line, and the case order follows the chain. Find the line the compares carry: the test written first is
on it, even when the lowered compares come in another order. In `Interior_c::SetTilesStatus` (#452) the tile
compares (`cbz`, then `cmp #3`) are on line 1597, two above the `status == 4` test (1599): the source tests
`== 3` first (with the nested status tests), then `else if (== 0)`, and each branch stores; the three stores sink
into the original's one.
