# Countdown loop with the decrement first in the body

Family: 4.5

**Symptom:** a loop guarded by `cmp n, #1; blt` whose counter starts at `n + 1` and is tested as `subs r0, #1; cmp r0,
#1; bgt` at the bottom, and the loop's variable isn't in the DWARF (no `Turn` or `i`): the loop counts its bound down
itself. Ours, a `for (Int32 Turn = 0; Turn < n; Turn++)`, counts up.

**Try:** `while (n > 0) { n--; ... }` with the decrement as the body's first statement (the line table gives it its own
line after the loop's). `while (n--)` and `while (n) { n--; ... }` gave other code. `CRope::Update`'s turn loop over
`Orientation`. See also the `while (len-- > 0)` row in §4.5.
