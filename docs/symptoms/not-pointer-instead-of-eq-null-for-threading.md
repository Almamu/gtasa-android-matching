# A second null test threaded per predecessor instead of the first: `!p` against `p == NULL`

Family: 4.2

**Symptom:** a loop body tests the same pointer twice (`if (!pPreviousTrain) ... else ...`, then later
`if (!pPreviousTrain) { engine } else { ... }`), after an earlier `if (bIsMissionTrain && !pPreviousTrain)` block.
The original threads the first test from that block (the block falls straight into the `then` side) and keeps the
second test there, with a bool phi for a later `if (pPreviousTrain)`; ours threads the second test per predecessor
instead (JumpThreading's trace: "FOUND condition ... for pred" on the join block) and keeps the first one
(`CTrain::CreateMissionTrain`, 932 bytes against 920).

**Try:** read the test's column: line 2321's compare is at column 7, the start of the condition, which fits
`if (!pPreviousTrain)` and not `if (pPreviousTrain == NULL)` (that one's compare would sit at the `==`). Spelling it
`!pPreviousTrain` gave the original's control flow (only a phi order was left, `mem2reg-phi-order.md`). Why the
early IR's `xor (icmp ne), true` threads differently from `icmp eq` is **unconfirmed**: diff
`-mllvm -debug-only=jump-threading` and the IR after the first SimplifyCFG for both spellings.
