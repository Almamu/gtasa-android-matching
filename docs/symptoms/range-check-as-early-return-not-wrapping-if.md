# Range check written as an early return, not as an `if` around the loops

Family: 4.2

**Symptom:** a function that checks some bounds and then loops over them comes out a few bytes off, with the loop
guard (`y <= nTop`, `cmp`/`bgt`) tested before the range checks in ours and after them in the original, and other
values spilled around it. The line table gives all the range checks one line and column (a single statement).

**Try:** turn `if (in range) { for ... }` into `if (out of range) return;` followed by the loops at function level.
`CPhysical::Add` (Physical.cpp) matched, 496 bytes, with
`if (nLeft < -120 || nLeft > 120 || ... || nTop > 120) return;` instead of an `&&` chain wrapping the loops.
