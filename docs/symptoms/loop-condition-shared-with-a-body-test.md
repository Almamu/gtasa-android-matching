# GVN shares the loop condition with a body test the original keeps apart

Family: 4.5

**Symptom:** In a counted loop with an `if (i + 1 < N)` in its body, the original tests `i != N - 2` (`cmp r4, #9;
bne`), passes a constant to the else branch's call (`movs r2, #0xa`, the value GVN knows there) and tests the latch
as `(i + 2) <= N` (`adds r0, r4, #2; cmp r0, #0xa; bls`). Ours computes `i + 1` once and branches on the same
compare in the body and at the latch (`add.w fp, r4, #1; cmp.w fp, #9; bhi`), and the else branch gets a register.

**Try:** Spell the loop condition with the same `+ 1`: `for (uint16 lwt = 0; lwt + 1 <= 10; lwt++)` (`lwt + 1 <
11` gives the same code), not `lwt < 10`, whose widened `lwt.next < 10` is the very compare of `lwt + 1 < 10` and
gets shared (`CStats::ConstructStatLine`, case 329). The line table's column for the latch's add (1383:33) sits on
the `+` of `lwt + 1`, where `lwt < 10` would put the `<`.
