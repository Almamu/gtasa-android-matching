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

An intervening pointer test matters for flag members too. In
`CTaskComplexProstituteSolicit::IsTaskValid`, testing `bInVehicle`, then
`bIsBeingArrested`, then `m_pMyVehicle` folds the two flags together and gives
304 bytes instead of 308. The order `bInVehicle`, `m_pMyVehicle`,
`bIsBeingArrested` matches all 308 bytes, including the separate arrested exit
(`popmi`). The last two tests can be one `!m_pMyVehicle || bIsBeingArrested`
condition. The original line 4746's columns put the vehicle test before the
arrested test, even though its machine code reads/tests the arrested flag first:
instruction order alone was misleading. Both Linux and Windows NDK r15c builds
confirm this order; no extra local or barrier is needed.
