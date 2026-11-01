# `ands` instead of `tst` from an `||` operand order

Family: 4.2

**Symptom:** the original tests an inlined getter's bitfield with `ldr` + `ands r0, r0, #mask` + `beq`, and the
line table gives the `ands` and its branch the inline's header line, not the caller's; ours has `tst` with the
caller's line. Other users of the same inline have `tst` in both.

**Try:** swap the `||` (or `&&`) operands so the inline call comes first, even though the binary tests the other
operand first. In `CAttractorScanner::ScanForAttractorsInPtrList`,
`if (!pEntity->GetIsStatic() || pObject->bHasExploded) continue;` matches: the getter's load then sits in the first
block and the second test reuses a word already loaded for `bEnable` (likely why its block passes the bonus-instruction limit), so SimplifyCFG merges both
branches into one `or i1`; ISel splits it again (`FindMergedConditions`) with the `and` in another block than its
compare, so it isn't selected as `tst`, and MachineSink plus the peephole optimiser make it `ands`. A `const bool`
local for the call gives the same bytes but isn't in the DWARF. Related: `flag-test-and-order-keeps-word-ands.md`.

Also `CTaskSimpleDie::ProcessPed` (TaskBasic.cpp): the original tests `bIsInWater`, `bCoorsFrozenByScript`, then
`GetUsesCollision()` (`ldr; ands; beq`), but the line table puts the `||`s of line 413 at columns 3 and 32, with
exactly 25 characters between them: `!pPed->GetUsesCollision()`. Written `bIsInWater || !pPed->GetUsesCollision() ||
bCoorsFrozenByScript || ...`, SimplifyCFG folds the frozen test into the collision test's block (`and i1`, the bit
test first) and the in-water block keeps its own branch; written in code order, the two bit tests of one word fold
into one `tst` instead and the function is 4 bytes longer.

Also with a plain bool member: `CInterestingEvents::Add` (PedIntelligence.cpp) tests `pEntity` first and then
`m_bIsActive` with `itt ne; ldrbne; andsne r0, r0, #1; beq`; `if (!pEntity || !m_bIsActive)` gives `lslsne` instead.
`if (!m_bIsActive || !pEntity)` matches, and the line table agrees: the `||` sits at column 18, twelve characters
(`!m_bIsActive`) after the condition's start.
