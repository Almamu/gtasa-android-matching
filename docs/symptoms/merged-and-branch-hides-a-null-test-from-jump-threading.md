# A call is duplicated into a null-test path: the original's test was merged into an `and` first

Family: 4.2

**Symptom:** as in `jump-threading-cost-at-threshold-duplicates-a-call.md`: a later block (call, compare, `and`
with an earlier `p` test) is copied by JumpThreading into the path where `p` was null, and the original calls once.
The original's columns put the first branch of the earlier test at the condition's start (a lone `if`'s branch, not
an `&&`'s left side) and a member's load 6 columns later.

**Try:** the earlier test as two nested ifs, the other operand first: `if (this->pDriver) { if (pEnt && ...) ... }`.
The first SimplifyCFG folds the two branches into one `br (and pDriver != 0, pEnt != 0)` before the first
JumpThreading, and a false `and` says nothing about `pEnt`, so `ComputeValueKnownInPredecessors` finds no constant on
that edge and nothing is threaded (whatever the block costs). The merged branch keeps the outer `if`'s location (the
condition's start), the second compare of ISel's split has none, and `this->` puts `pDriver`'s load 6 columns after
the start. `CAutomobile::VehicleDamage` (#811).
