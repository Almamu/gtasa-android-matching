# A speculated select into the return block gets its own ret

Family: 4.2

**Symptom:** arm64 only (armv7 ties). A block ends in `csel x0, xzr, x19, ne; b <epilogue>` (or a `cbz` goes to a shared
`mov w0, wzr`) where ours has `csel x19...` falling into `mov x0, x19`, and the epilogue's line is `:0`, a tail merge of
two `ret`s with different locations. One `ret` in the IR can't give that.

**Try:** `SimplifyCFG` speculates `if (c) x = v;` into a select at the branch, leaving `br c, J, J`. If `J` has become a
block of phis and a `ret` by the time the return block is visited in that same pass, `SimplifyCondBranchToTwoReturns`
makes a `ret` right there, with the branch's location. So the `if`'s join must fold into the return block: every path
that shares a predecessor with it blocks that, like a `break` out of a scope with locals (its cleanup goes to both).
`CTaskComplexCopInCar::ControlSubTask` needed the rest of the function in the `else` of the first `if` and no `break`
in the scoped block; `CEventPotentialWalkIntoPed::AffectsPed` needed `if (!a || !b) return false; return true;`
rather than `return a && b;`. Check with a `ret` moved by hand in the optimised IR (§5), then
`-mllvm -debug-only=simplifycfg` (`CHANGING BRANCH TO TWO RETURNS`).
