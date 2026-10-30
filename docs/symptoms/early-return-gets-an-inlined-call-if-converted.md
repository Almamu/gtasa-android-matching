# An early return gets an inlined call if-converted

Family: 4.2

**Symptom:** A small function inlined into a bigger one ends with a conditional call. The original predicates the
call (`itttt eq` ... `blxeq`), ours branches around it (`cbnz` over `movs`/`bl`). The function's own out-of-line
copy matches either way.

**Try:** Write the tests as an early return, with the call at the function's depth:
`if ((a && !b) || c || !d) return; Call();`. Don't write `if (d && !(a && !b) && !c) Call();`. The line table shows
which: the call's column is the function's depth. The `||`/`&&` columns give the operands' order. Fixed
`CHud::DrawMissionTimers` inlined into `CHud::Draw`.
