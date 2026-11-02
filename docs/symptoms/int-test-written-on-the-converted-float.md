# An int test written on the float it converts to

Family: 4.6

**Symptom:** a condition on two ints `x` and `y` (`!(x == 0 && y == 0)`) and a third term: the original tests `x`,
then the third term, then `y` (the int compares at line 0), where ours merges `x` and `y` into one `orrs` or tests
them together before the third term; no order or spelling of the int terms helps.

**Try:** compare the floats made from them: `!(curPos.x == 0.0f && curPos.y == 0.0f)` with
`CVector2D curPos((float)x, (float)y)`. InstCombine folds `(float)x == 0.0f` into `x == 0` only after SimplifyCFG
has arranged the blocks, so `x` and `y` never meet in one block. The line-0 int compares are the hint.
`CTouchInterface::Clear`; its release loop also needed an if/else-if pair with identical bodies as one
`(Coords(...) == true || flags & 0x100)` term of the enclosing `if` (the original's `cmp r0, #1` is the split `or`,
and its flag test carries the enclosing condition's first column).
