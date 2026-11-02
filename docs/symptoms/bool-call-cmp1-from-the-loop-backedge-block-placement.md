# A bool call's `cmp r0, #1; bne` from where LoopSimplify puts the loop's backedge block

Family: 4.2

**Symptom:** inside a loop, a nested `if (f())` on a `bool` call is tested with `cmp r0, #1; bne <latch>` in the
original and with `cmp r0, #0; beq <latch>` in ours; everything else matches, the optimised IR is the same but for
the order of its blocks, and `!`, `== true`, casts and turning the `if` around don't help (only a fake bool local or
merging the call into the enclosing `if`'s condition do, and the line table rules both out). SelectionDAG builds
every `br i1 %c` as `%c == true` and inverts it when the true successor is the next block in the IR, which gives
`cmp #1; bne`; so in the original the call's block was followed by its `then` block, in ours by the loop's backedge
block. LoopSimplify creates that block (`while.cond.backedge`) right after the *last* predecessor in the header's
use list, which is the oldest edge into the loop condition, so the order in which the early SimplifyCFG folds the
nested `if.end` blocks into it decides where it lands.

**Try:** an edge into the loop condition made earlier than the call's false edge: a `continue;` at the end of the
innermost block (`CGarage::TidyUpGarageClose`: `continue;` after `delete pVeh;` in the `if (bRemove)` block, where
the original has one line more than its closing braces need; an empty `else {}` on either `if` gives the same code
but not the line count). Find it by printing the header's predecessors after each pass
(`-mllvm -print-after-all -mllvm -filter-print-funcs=...`, the `; preds =` line of `while.cond`): the block listed
last before `%entry` is where the backedge block goes.
