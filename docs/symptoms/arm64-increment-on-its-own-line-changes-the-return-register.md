# An increment on its own line keeps a counter in the return register

Family: 4.9

**Symptom:** arm64, a function returning a counter: the original keeps it in `w0` from the start and moves `this`
to `x8` (`mov x8, x0` first), ours keeps `this` in `x0` and the counter in `w8` with a `mov w0, w8` before `ret`.
Every instruction lines up; the location lists agree.

**Try:** the line table: `CPathFind::RecordNodesInCircle` has the inlined `Set` on line 4086 and the increment on
4087, so `Nodes[iNoOfNodes].Set(Region, Node); iNoOfNodes++;`, not `Nodes[iNoOfNodes++].Set(...)`. Same code on
armv7. (IR round trips of arm64 code: `tools/cc.sh --arch arm64 --ir` doesn't apply `-ffp-contract=fast` to IR
input, so add `contract` to the function's `fmul`/`fadd`/`fsub` first or the fused ops come apart.)
