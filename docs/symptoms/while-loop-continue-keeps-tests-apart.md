# A while loop's continue keeps a condition's tests apart

Family: 4.5

**Symptom:** a counting loop over an array whose body starts with `if (p && p->Call() && !p->bFlag) { ... }`.
Ours tests the call's bool as `cmp r0, #1` and if-converts the flag test into it (`itt eq; ldrbeq; lslseq.w`), and
places the loop's top blocks after the body (an extra `b` into the loop, 4 bytes longer); the original keeps
separate branches (`cmp r0, #0; beq`, then `ldrb; lsls; bne`) at the loop's top. Spelling the condition differently
(`== true`, `== false`, `!= NULL`, separate ifs, `continue` in a `for`) changes nothing. An IR experiment shows
the cause: the original's IR doesn't have the flag test's block straight after the call's block. Moving that
block anywhere else in the IR's block order (`-S -emit-llvm`, then compile the `.ll` with
`-Xclang -disable-llvm-passes`) matches, because the branch on the call is no longer inverted for a fall-through
and the if-converter doesn't see a triangle.

**Try:** a `while` loop whose decrement precedes an early `continue`, so the `continue` jumps to the condition
rather than to a `for`'s increment: `n = 16; while (n > 0) { p = a[n]; n--; if (!p || !p->Call() || p->bFlag)
continue; ... }`. The line table supported it: the latch's column is the `>` of `while(n > 0)`, and line 241's
columns fit `!p || !p->IsPointerValid() || p->...bInVehicle` (two `||` columns, no `!` before the third operand).
`CShotInfo::Update`.
