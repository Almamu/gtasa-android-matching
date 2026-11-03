# `!=` chains in one big `if` look like a row of switches

Family: 4.1

**Symptom:** the original has several bit-test or range dispatches on one value (`cmp r1, #0x11; bhi; movs r0, #1;
lsls; tst` with a case mask), each at the same column on successive lines (column 7 for six tabs), as if each were a
`switch` statement; some of their cases jump straight to a later switch's case bodies or past it (jump threaded), and
one value range is tested twice (`subs r0, r1, #2; cmp r0, #2; blo` then `cmp r1, #2; blo`). Written as switches with
`goto`s out of them, ours is the right size but far off (idiff 0.83), with a cleanup-destination dispatch
(`movs r0, #N`) where the gotos leave a local's scope.

**Try:** one `if` whose condition spans the lines, each continuation line starting with `&&` (the column is the
`&&`'s, not a `switch` keyword), the value tests written as `x != A && x != B && ...` (SimplifyCFG turns each chain into
a switch and folds it into the `else` branch's `switch`, so the cases the else would return for go straight there),
and the `else { switch (x) {...} }` one tab deeper. Groups that depend on flags are `(flagA && flagB) || (x != 5 &&
...)`. `CTaskSimpleClimb::ScanToGrabSectorList` (TaskJumpFall.cpp) went from 0.83 to matching with no gotos; the
first chain had to be `!= 0 && != 1 && != 2 && != 3` (written `!= 2 && != 3` first, the two range tests come out in
the other order).
