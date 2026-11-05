# arm64: `cset; cset; and; tbz` where ours has `fcmp; fccmp; b.ne`

Family: 4.2

**Symptom:** an `a == 0.0f && b == 0.0f` test is `fcmp, cset, fcmp, cset, and, tbz w8, #0` in the original and a
conditional compare in ours. The tree the conditional compare needs is only seen when `visitBr` inverts the branch,
which it does when the true block is the next one in the IR. A `br` to a true block that isn't next (an arm that comes
later, or a phi's edge straight to the join: `b = (x == 0 && y == 0) ? 0 : f(x, y)`) keeps the `and`, and it's then
lowered to `TBNZ`; block placement may flip it to `tbz`.

**Try:** put the false arm first in the IR. In `Process_1rstPersonPedOnPC` the line table also interleaves the arms
(5111-5112, 5116-5117, then 5123-5124, 5128-5135): two tests of the same condition, the second `if (!(...))` with the
mouse arm first, threaded into one. Keep the condition one SSA value in both, or the second test isn't threaded before
Reassociate: on armv7 it took `(x == 0.0f) & (y == 0.0f)`, since `&&` leaves two blocks there.
