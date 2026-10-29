# A negated bool local is tested after the other condition

Family: 4.2

**Symptom:** a condition `!b && x != K`, where `b` is a `bool` local computed once and tested in several places, is
evaluated the other way round in ours: ours loads and compares `x` first, then tests `b`. The original tests `b`
first (`vcmpe`; `bgt skip`) and loads `x` after it.

**Why:** `b` has several uses, so instcombine can't fold the `!` into its compare and keeps a `not` (`xor i1 b,
true`). When SimplifyCFG merges the two tests into one `and`, instcombine orders the operands by complexity, and
a `not` ranks below a compare, so it ends up as the second operand. The backend splits the `and` into branches in
operand order.

**Try:** write the test without the `!`: `if (b || x == K) {} else { ... }`, an empty `if` with the body in the
`else`. The merged condition is then `or(b, x == K)` with no `not`, and `b` is tested first.
`RenderScene`'s `bUnderWater` water tests in `Code/Core/Main.cpp`: the IR (`tools/cc.sh ... -S -emit-llvm`) shows
the operand order directly.
