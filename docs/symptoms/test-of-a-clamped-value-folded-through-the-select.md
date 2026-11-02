# A test of a clamped value folded through the clamp's select

Family: 4.6

**Symptom:** a value is clamped (`if (x < 0.0f) x = 0.0f;`, a `vmax` in the original at the `if`'s column), and a
later `if (x < 0.0f) ... else ...` on the clamped value is kept in the original (`vcmpe s20, #0` on the `vmax`'s
result, then a selected divisor). Ours drops the test and keeps only the else arm (16 bytes short). Writing the clamps
with `CMaths::Max`/`Min` keeps the test, but the DWARF has no inlined `Max`/`Min` there.

**Try:** the same compare with the arms swapped: `if (x >= 0.0f) a; else b;`. After SimplifyCFG turns the clamp into
`select(x < 0, 0, x)`, EarlyCSE's InstSimplify threads `x < 0` through the select (`ThreadCmpOverSelect`): the true
arm gives `0 < 0`, false, and the false arm is the select's own condition, so the test folds to false. With `>=` the
false arm is the inverse compare, which `isSameCompare` doesn't recognise, and the test stays; the select's
condition still makes the `vmax`. `CMaths::Max` (`select(x > 0, x, 0)`) kept the test for the same reason. Both
clamps of `WorkOutRatios` (`CClothesBuilder::CreateSkinnedClump`, #1083) are then plain `if`s, as the line table
says.
