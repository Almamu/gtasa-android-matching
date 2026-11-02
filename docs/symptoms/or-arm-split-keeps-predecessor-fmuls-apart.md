# An `== a || == b` arm that is two arms in the original

Family: 4.2

**Symptom:** A flag set to `a` or `b` (each with a `fSpeedLimit *= c` in its own block) is tested later by
`if ((n == a || n == b) && ...)`. Ours keeps the same instructions, but the flag's location list loses its `=a`/`=b`
entries and the greedy allocator swaps two float registers elsewhere in the function. In the original, the constants
are loaded with the `*=` lines' locations, the shared multiply and the arm's first test have no location (line 0, a
machine tail merge), and the line table leaves about six lines with no rows after the arm. In ours, jump threading
sends both `*=` blocks to one join, and SimplifyCFG's `SinkThenElseCodeToEnd` sinks their `fmul` into it as a phi of
the constants. That empties the blocks and drops their debug values.

**Try:** Two arms with the same body: `if (n == a && ...) { ... } else if (n == b && ...) { ... }`. The threaded copies
then go to different blocks, nothing is sunk at the IR level, and the branch folder merges the copies later.
`CPhysical::ApplyCollisionAlt` (Physical.cpp, #1259) matched with this change, along with
`each-branch-returns-on-its-own-for-the-tail-merged-call.md`.
