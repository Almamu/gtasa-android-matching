# An if-converted && or || test branches to its early exit

Family: 4.2

**Symptom:** a two-part test `cmp a, #X; it eq; cmpeq b, #Y` is followed by `beq ok; b error` in ours and by
`bne error; b ok` in the original, same size, and no source form of the condition (`||`, `&&`, `!`, nesting, arms
swapped) moves it.

**Try:** look past the condition's spelling. ISel splits the `or`/`and` into two blocks and if-conversion predicates
the second into the first (a triangle, "Triangle rev" in `-debug-only=ifcvt`); the branch it adds goes to the second
test's early exit (`beq ok`), and block placement reverses it only when the other edge is the likelier. Splitting one
50/50 IR branch leaves the converted edges at exactly 50/50, so placement keeps `beq`; two separate 50/50 IR branches
(not merged by SimplifyCFG) would leave the error edge at 75% (unconfirmed: in IR experiments, moving the error block
to the function's end gave `bne error` but changed the tail merge; splitting the `or` by hand let codegen merge the
second test with an earlier `switch` on the same value). Read the edge probabilities in
`-print-after-all`'s "If Converter" and "Branch Probability Basic Block Placement" dumps (`tools/cc-debug.sh`).
`_rwOpenGLGetRasterFormat` (baintogl.cpp, #1240), unsolved.
