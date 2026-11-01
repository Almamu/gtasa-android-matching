# A test the original never makes on one path: it's inside the other branch

Family: 4.2

**Symptom:** an `if` after an if/else tests flags that the first branch may have changed (`CTrain::ProcessControl`'s
passenger block, `bDoorsReady && bAtStation && !bEngine && ...`, after `if (bEngine) {...} else {...}`); ours
reloads the flags and tests them on both paths, the original jumps from every path of the first branch straight
past the test and tests the second branch's flags in the register it loaded at the top (`and r0, r5, #0xb`).
Nothing proves the bits unchanged on the first path (it stores to the same flags word through a pointer).

**Try:** move the block into the other branch. The column of the condition says how deep it is (here `if(`
three tabs deep: `&&` at column 33); the now-redundant term (`!bEngine`) stays in the source and in the code.

The same shape one level down: in `CRope::Update` (Core/Ropes.cpp) the original's `if (pWeightPhys)` null path
branches straight to line 738's `m_pWinchCarriedObject` load, past the hook block's `if (m_pWinchCarriedObject)`
(725:9, four tabs deep, one deeper than `if (pWeightPhys)` at 676:8): the block is the last statement inside
`if (pWeightPhys) { ... }`. Ours had it after that block, so the null path re-tested the member and GVN made line
738's load a phi of null and a reload (5432 -> 5464 of 5468 bytes once moved).
