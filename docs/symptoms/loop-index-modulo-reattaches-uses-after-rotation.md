# A loop index taken modulo the count: `i0 = i % N` next to `i1 = (i + 1) % N`

Family: 4.5

**Symptom:** a loop over a closed route's segments (`v0 = Get(i0)`, `v1 = Get(i1)`, i1 the next point wrapping to 0)
matches except for registers round the loop (`this` and the strength-reduced pointer swapped, the increment placed
elsewhere, or a few bytes more); the draft's own optimised IR, emitted as text and compiled with
`-disable-llvm-passes`, gives other code, so it's the counter's in-memory use-list order (LSR walks its users in
that order). i1's `cmp`/`it eq; moveq #0` has no line in the original: indvars' remainder elimination turned
`(i + 1) % N` into a select without a location, so the source wraps with `%`.

**Try:** write the current index the same way, `const int i0 = i % N;`, and the next one from the counter, `(i + 1) %
N` (not `i0 + 1`). Indvars replaces `i % N` by `i` after LoopRotate (which reverses the counter's uses, leaving the
frontend's `i + 1` newest), so the Get(i0) GEPs are reattached last and become the newest uses, as in the original.
`CTaskComplexFollowPatrolRoute::CreateFirstSubTask` and `CTaskComplexFollowPointRoute::CreateFirstSubTask`
(TaskGoTo.cpp; the latter also needed its second loop's `fMinDist = FLT_MAX;` before the `if`). Seen with
`ul.sh`-style dumps: `-c -emit-llvm -Xclang -emit-llvm-uselists -mllvm -opt-bisect-limit=N`, then the NDK's
`llvm-dis -preserve-ll-uselistorder` (a `uselistorder` directive gives each use's new position, uses listed in
reverse textual order).
