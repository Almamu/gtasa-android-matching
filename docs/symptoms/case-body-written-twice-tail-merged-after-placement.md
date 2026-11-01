# A case body written twice, tail-merged after block placement

Family: 4.1

**Symptom:** a jump-table switch's `case A: case B: case C:` block sits right after the table in ours but further down
in the original (after another case's code), and its instructions have line 0 in the original's line table although
they're a plain call and a store.

**Try:** the original has two copies of the body under different labels (`case NONE:` and `case END_LEISURE: case
END_NOW:`), so no single successor of the table outweighs the others and placement follows the other cases; the
branch folder then tail-merges the copies (merging their locations to line 0). Lines between the cases give where
the copies go (`CTaskSimpleUseGun::StartAnim`: both after the last case).
