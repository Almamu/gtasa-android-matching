# An `||` chain of `Type == A || Type == B || bFlag` tests the bool first

Family: 4.2

**Symptom:** the original compares `Type` with both constants first (`cmp #A; it ne; cmpne #B; beq`) and only then
the bool (`cmp rX, #1; bne`), but ours tests the bool first (`cmp rX, #0; bne`), then a two-case switch on `Type`.
SimplifyCFG folds the three branches into one `or` and turns it into a switch with the bool as its "extra case",
which LLVM 5's `SimplifyBranchOnICmpChain` always branches on first; every operand order and `== true` spelling
compiles the same.

**Try:** the negated `&&` form, `if (!(Type != A && Type != B && bFlag == false))`: the line table's columns tell
it apart (the merged `Type` tests sit at the first `&&`'s column, the bool test at the condition's start).
`CPickups::GenerateNewOne` (pickups.cpp) matched with it, together with `separate-ifs-keep-per-case-adds.md`.
