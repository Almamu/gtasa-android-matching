# A loop entered at its body with the counter test at the bottom

Family: 4.5

**Symptom:** The original starts the counter at 0 and branches straight into the loop body. Its test sits at the
bottom (`cmp r5, #0x1e; bgt exit; adds r5, #1`), and paths that already know the counter is small jump past the
compare to the `adds`. Ours, from `while (i++ <= 30)`, peels the first test (`movs r0, #1` as the start value) and
is 4 to 40 bytes longer.

**Try:** A `for (i = 0; i < 32; i++)` loop, with the tests in the body written against the same `i`
(`CPickups::CreatePickupCoorsCloseToCoors`). The line table helps: the loop's compare is at the `for` keyword's
column and its `++` is on the same line.
