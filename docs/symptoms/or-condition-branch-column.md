# The `if (` column on a compare that the draft's `||` puts at the operator's column

Family: 4.11

**Symptom:** a compare and its branch carry the `if (` condition's column in the original (tabs + 5), while the
draft, which tests the same thing as one operand of an `||`, gets the `||`'s column there (`tools/lines.py --cols`).

**Try:** clang gives the left operand of an `||`/`&&` the operator's location and the right operand of the
top-level one the condition's (`EmitBranchOnBoolExpr`), and SimplifyCFG's `FoldBranchToCommonDest` keeps the left
operand's branch when it merges the two, so after jump threading drops the other operand the survivor still has the
`||`'s column. A branch at the condition's column is the right operand of a top-level `||` whose left operand's
branch was never merged with it, or a condition without `||` at all. In `CWeather::Update` the fade-out test
(`hCurrent >= hEnd`, 648:7) has the condition's column although the inside-building path (`bFadeOut`) reaches the
same block: neither operand order of `hCurrent >= hEnd || bFadeOut` gives it (cleanup issue #1087).
