# `!=` rather than `!(a == b && ...)` keeps a block for a phi's constants

Family: 4.2

**Symptom:** A condition's blocks all line up and the function is one instruction short. Where ours sets a joined value
to a constant before the branch (`fmov s2, wzr` before an `fcmp`), the original has a block of its own after the
`then` arm, reached by the branch, holding those moves; the load before the compare gets another register.

**Try:** Write the test with `!=` and `||`: `(a != 0.0f || b != 0.0f) && ...` rather than `!(a == 0.0f && b == 0.0f) &&
...`. Both give the same control flow, but not the same compares in the IR. `CTouchInterface::Clear` (#1776): only the
first group's spelling matters; armv7 matches either way. **Unconfirmed** why: the compares' kind sets the branch
probabilities, and the likely mechanism is CodeGenPrepare keeping or dropping the empty block by frequency; check with
`-mllvm -print-after-all`.
