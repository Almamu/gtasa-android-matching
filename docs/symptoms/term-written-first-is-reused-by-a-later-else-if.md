# A term written first is computed once for an else-if chain

Family: 4.2

**Symptom:** in an `if / else if` chain the original computes an expression (`pPed->GetPosition().z - 1.0f`: the
matrix pointer, the select, the load and the `vadd`) in the block of the first `else if`, before a branch that
doesn't need it, and reuses the register in the next `else if`; ours computes it in both, 20 bytes longer. The line
table has the expression's columns (38, 40) before the column of the first branch it guards (59).

**Try:** write that operand first in the earlier condition: `else if (fZ1 > pPed->GetPosition().z - 1.0f &&
fZ1 < 5000.0f && ...)` instead of `fZ1 < 5000.0f && fZ1 > pPed->GetPosition().z - 1.0f`. SimplifyCFG still
merges both compares into one branch block (the binary tests the constant first), but the expression now dominates
the later `else if (fZ2 > pPed->GetPosition().z - 1.0f)` and GVN reuses it (`CPedStuckChecker::TestPedStuck`).
