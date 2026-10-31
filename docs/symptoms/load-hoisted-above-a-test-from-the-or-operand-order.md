# A member load hoisted above a test from the || operand order

Family: 4.2

**Symptom:** two arms of an `if (flag && (a || m_x == 0.0f)) ... else if (!flag && (b || m_x == 0.0f))` chain each
load `m_x` in ours; the original loads it once, before the test of `flag`, and still tests `a`/`b` first.

**Try:** put the member's test first in both `||`s (`m_x == 0.0f || a`): both arms then start with the load, which
SimplifyCFG hoists into the block before the branch, while the compares keep the original's order in the machine
code. `CTaskSimpleSwim::ProcessControlInput`'s `m_fDiveSurfaceSpeed` (lines 2036-2040, 2720 to 2716 bytes); the
columns there don't settle the order (unconfirmed).
