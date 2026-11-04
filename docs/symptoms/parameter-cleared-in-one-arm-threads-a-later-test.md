# A parameter cleared in one arm threads a later test away

Family: 4.11

**Symptom:** a block that only one arm of an if/else should run needs a branch around it to match (without one,
GVN's scalar PRE adds phis), but its columns put it at the arm's depth rather than nested in an `if`, no row is left
for any condition, and a parameter's location list in the original ends with a constant (`=0`) range the draft lacks.

**Try:** the block is a separate `if (param)` after the if/else, and the other arm assigns `param = false;` at its end:
jump threading resolves the test on both edges (LazyValueInfo knows the constant from the assignment and the argument's
value from the first branch) before GVN, so no test is left, while the `=0` range starts where the assignment is. A
compare repeated in the second test instead (`if (a && x <= y)`) doesn't thread (892 bytes against 874). Found in
`DecodeDXTColorBlock` (xboxtex.cpp, #1081), where `dwcmp.py --loclists` and the range's start address placed the
assignment at the end of the 4-colour arm. A store sunk into the join and threaded back keeps line 0, so check which
arm's stores keep their rows too.
