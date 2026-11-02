# A flag set from a compare, tested by a separate `if`

Family: 4.2

**Symptom:** Two arms that both end in the same store (`X = v;`) keep a store each in the original (branch folding
later shares one copy, with line 0), but SimplifyCFG's `SinkThenElseCodeToEnd` merges ours into one store in the
join. The original's test for the second arm is a compare at an `if` condition's *start* column (one term), although
the source needs more than one condition to reach that arm, and one predecessor (a block that sets a flag) jumps
straight into the arm with no test at all.

**Try:** A flag set earlier from the compare (`else if (hCurrent >= hEnd) bFadeOut = true;`), and the second arm as a
separate `if (bFadeOut)` instead of `else if (hCurrent >= hEnd || bFadeOut)`. Jump threading removes the test where
the flag is known (the first arm, the block that sets it to `true`) and re-emits the compare where it isn't, at the
`if`'s condition column; the join then has two conditional predecessors, which stops `SinkThenElseCodeToEnd`.
`CWeather::Update`'s heat haze (648:7; #1087) matched this way without the `__builtin_assume` it needed before;
setting the flag with a plain `if` instead of the `else if` gives the same code and DWARF.
