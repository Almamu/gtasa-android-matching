# Line-table columns give an if's nesting depth

Family: 4.11

**Symptom:** a function is a few bytes off around a run of tests of one global. The original keeps a redundant test
of a value it already knows (`movs r0, #3; cmp r0, #3; beq; b`) that ours threads away. Or a `cbnz` skips more calls
than ours does. No rewrite of the test itself changes it.

**Try:** read the original's columns (`llvm-dwarfdump --debug-line`, the function's address range). The original
source is indented with tabs, one column each, so a statement's column gives its nesting depth: a call at column 4
is three tabs deep, and `if (` at two tabs puts its condition at column 7. A `||`/`&&` branch takes the operator's
column, so an `if (bUnderWater || ...)` at column 19 sits at two tabs, not inside the block above it. In
`RenderScene` (Core/Main.cpp) the water test was a sibling of the `TypeOfMirror != 3` block, not nested in it. The
`TypeOfMirror == 0` block also had to hold the `MobileSettings::Get(MS_Visuals)` test (column 9 is four tabs).
The 3393 test is one `TypeOfMirror != 3 || Get(MS_CarReflections) == 3` condition with one call. Un-nesting the
blocks gave the original's control flow, with the tail-duplicated redundant test, and the function matched.
