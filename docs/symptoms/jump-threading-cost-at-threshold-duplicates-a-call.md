# A call is duplicated into a null-test path that the original doesn't duplicate

Family: 4.2

**Symptom:** a block that calls a function and then tests `call == this && p` (`p` already tested by an earlier `if
(p && q)`) appears twice in ours, once on the path where the earlier test found `p` null (8 bytes over), while the
original calls it once. Same on arm64. Jump threading copies the block: its duplication cost is the call (4) plus the
compare (1) plus the `and` (1), exactly the default threshold of 6, and the earlier test's `icmp ne p, null` is CSE'd
into it, so the edge's value is known. `CAutomobile::VehicleDamage` (#811) gives the whole function with the natural
`if (pEnt && pDriver)` once `-mllvm -jump-threading-threshold=5` is passed.

**Try:** a test the earlier `if` doesn't CSE (`pEnt == NULL` in the earlier condition leaves the later block a
compare of its own, cost 7), or any extra instruction in that block. Check a candidate with the threshold first: if
`-mllvm -jump-threading-threshold=5` makes the natural source match, the difference is only that cost. In `VehicleDamage` it wasn't the cost: the original's test was folded into an `and` before JumpThreading, so the edge
carried no known value (`merged-and-branch-hides-a-null-test-from-jump-threading.md`).
