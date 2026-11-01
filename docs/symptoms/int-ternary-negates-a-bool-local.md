# An int ternary keeps a bool local negated

Family: 4.8

**Symptom:** a bool local set by `cond ? false : f()` and tested once later (`else if (bLookLeft)`) is kept negated in
the original: an `eor rX, r0, #1` right after the call, with the ternary's line and column, the constant arm setting
`#1`, and the test's branch inverted, so the block for the `true` case is placed after its neighbour. Ours keeps the
call's result as it is and places the block first. `!` forms of the declaration give the original's size but not its
columns.

**Try:** an `int` arm, `cond ? FALSE : f()` (RenderWare's `FALSE` is `0`), so the ternary is an `int` converted to
bool: the conversion's `icmp ne` reaches InstCombine, which first flips it to `icmp eq` with the branch's successors
swapped (its canonical form for a single-use compare) and then folds it into the ternary's phi as the `xor` the
original keeps (`CCam::Process`, `bLookLeft`/`bLookRight`, #122). With `false` the phi is already a bool and nothing
gets negated.
