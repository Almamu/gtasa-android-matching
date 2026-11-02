# A null test hoisted by the first SimplifyCFG keeps `icmp ne` and flips loop-invariant spill order

Family: 4.9

**Symptom:** an `if (range) { if (p && ...) A else B } else { if (p && ...) C else D }` inside a loop matches except
for the slots MachineLICM gives the hoisted loop-invariant addresses (four `CTaskSimpleNone` vtables: each pair's
`else` arm comes first in the original, the `then` arm in ours). The optimised IR shows one shared `icmp ne p, null`
in the range block where the original's order needs `icmp eq` with the successors swapped. When the range test is a
single branch from the start (a `switch`, or one arithmetic compare), the first SimplifyCFG (before SROA and
InstCombine) hoists both arms' identical null tests into it; the shared compare has two uses, so InstCombine can't
canonicalise it to `eq`, and the dominator tree visits the `then` arms first.

**Try:** whatever keeps the arms different until after the first InstCombine: in
`CGroupEventHandler::ComputeResponseLeaderExitedCar` only a redundant test does it (`default: if (pVeh) { ... }`,
folded by EarlyCSE, still a FAKEMATCH, #1275), or one arm spelled `!(p == NULL) && ...`. An `&&` range test also keeps
the arms apart (the `else` arm has two predecessors) but is narrowed to i8 and leaves a `uxtb`. Check with
`-print-after-all`: the original's shape has the two `icmp eq` until the module-level SimplifyCFG hoists them.
