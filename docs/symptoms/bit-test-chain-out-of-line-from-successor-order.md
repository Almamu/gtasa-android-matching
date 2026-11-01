# An `if` chain of bit tests laid out at the end of the function: the first branch's successor order

Family: 4.2

**Symptom:** the original falls from a single-bit flag test (`tst #0x8000; beq skip`) into the rest of an `&&` chain;
ours branches out (`bne.w far`) and puts the whole chain after the function's return. `-debug-only=block-placement`
shows a 50/50 tie (`calcZeroHeuristics` skips single-bit `and` tests) won by the first successor.

**Cause:** the first successor is the IR branch's true target. InstCombine canonicalises a one-use `icmp ne` branch
condition to `icmp eq` with the targets swapped, so the skip block comes first; swapping it back by hand in the IR
(`icmp ne`, chain first) lays the chain out as the original in `CPed::PreRenderAfterTest` (#154). Separately,
SimplifyCFG merges a cheap later test of the same i128 flags load into the previous test's block (`and i1`), and
Reassociate orders that `and` by rank, so the flag test whose load sits in an earlier block is emitted first.
Unresolved there: which source shape keeps the branch un-canonicalised (a second use of the compare would).

**Try:** compare the `br` in `-print-after-all` with the original's fall-through; look for what gives the compare a
second use or keeps the condition from being a lone `icmp ne`.
