# A bool flag and a pointer test merge into one or, or stay two branches, by their order

Family: 4.2

**Symptom:** the original tests a pointer (`cbz`) and then a bool phi (`cmp rN, #1; bne`, the second test at line 0)
as two branches to the same skip block; ours computes both at once (`cmp; it ne; cmpne; beq`), and later code sees
the bool through a normalising `it ne; movne rN, #1` copy.

**Try:** the other `&&` order. With `pTargetEnt && bPlayerFired && ...` SimplifyCFG folds the flag's test (one
compare in its block) into the pointer test's branch as an `or`; with `bPlayerFired && pTargetEnt && ...` the flag
is the phi that jump threading works on, and the code comes out as the original's: the pointer test first (with the
first `&&`'s column) and the flag after it at line 0. In `CWeapon::Fire` (`Weapon.cpp`, the `Say` after a shot), it
made the whole post-switch part identical but for registers.
