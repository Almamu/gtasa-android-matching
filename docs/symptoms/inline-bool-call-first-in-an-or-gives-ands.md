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
