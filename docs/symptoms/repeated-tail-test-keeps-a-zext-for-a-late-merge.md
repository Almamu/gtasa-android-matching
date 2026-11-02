# A repeated tail test lets the late SimplifyCFG merge an `&&` with its first term first

Family: 4.2

**Symptom:** an `if (fA > K && (nFlags & 2))` is one merged block in the original (`vcmpe; ble`, then `ands rX,
rFlags, #2; beq` at the `&` operator's column, with a `uxtb` of the flags scheduled up in the block before), while
ours tests `& 2` in its own block (`tst.w` at the condition's column, the `uxtb` further down). IR surgery that merges
them gives the right bytes only with the float test first, but any merge made before Reassociate puts the
lower-ranked flags test first. The code after the `if` (the function's last test) has line 0 in the original, and
lines after the inner condition have no rows.

**Try:** a copy of the final test inside the branch that otherwise falls through to it (`if (...) { if (fRandAttack >
0.5f && (nCurrentComboFlags & 1)) return MATTACK_2; return MATTACK_1; } else return MATTACK_3;` in
`CTaskSimpleFight::ChooseAttackAI`). The copy uses the flags' zext on both sides of the `&&`, so GVN's PRE moves it up
into the test's block and only the late SimplifyCFG (after Reassociate) merges the second term, keeping the source
order; the two copies of the tail are sunk into one, which is why its rows are line 0.
