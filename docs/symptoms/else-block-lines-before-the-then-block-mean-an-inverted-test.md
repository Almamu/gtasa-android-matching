# The else block's lines come before the then block's: the test is inverted

Family: 4.2

**Symptom:** an `a || b || c == X || c == Y` test that no operand order or grouping reproduces: the original tests
the two pointers as one `cmp`/`cmpeq` before the folded `(c | 4) == 37` compare, ours puts the compare first
(InstCombine's `(A | B) | C` icmp fold makes `or(fold, A | B)`), and the blocks after it are laid out differently
(`CTaskSimplePlayerOnFoot::ProcessPlayerWeapon`, line 634).

**Try:** check the line numbers of both arms in the line table (`tools/lines.py`): there the `else` code (lines
638-646) came before the `then` code (658-702), so the source tests the negation, `!a && !b && c != X && c != Y`,
with the arms swapped. The `and` chain then merges in the order the compare fold keeps and that test matched (idiff 0.933
to 0.971). An inverted test and swapped arms often compile to the same branches, so the line order is the evidence.
