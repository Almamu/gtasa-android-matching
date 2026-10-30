# A bool call tested with `cmp #1` in the original, `cbz` in ours

Family: 4.2

**Symptom:** the original compares a bool call result with `cmp r0, #1; bne`, ours with `cbz`/`cbnz`, and ours is
2 to 4 bytes shorter. The call sits behind other conditions (`if (a && b) { if (Call()) ... }` in ours).

**Try:** make the call the last operand of the same `&&` chain: `if (a && b && Call())`. The line table shows it:
the call's column falls on the `if` line after the last `&&` (`tools/lines.py`, or `llvm-dwarfdump --debug-line`
for the columns). `CCollision::SphereCastVsEntity`'s double-sided `SphereCastVersusVsPoly` tests (lines 7934 and
7977, column of the call = column of the second `&&` + 3) matched this way.
