# Line-skipping test placed after the loop body, compared in source order

Family: 4.5

**Symptom:** a `LoadLine` loop that skips `'#'` and empty lines: the original jumps from the preheader to the test,
places the body above it (ending in a `b` to the latch) and compares `'#'` first (`cmp #0x23; it ne; cmpne #0`),
4 bytes longer or more (other registers follow: 16 bytes in `CTaskSimpleFight::LoadMeleeData`); ours makes a
two-case switch (0 first) that falls into the body. Every `while`/`for`/`do`/`continue` shape of a single loop
compiles like ours.

**Try:** a dead counter increment at the end of the loop body, after everything the `continue` skips: `lineNo++;`
(`LoadMeleeData`, whose DWARF lists `uint8 lineNo` as a constant 0 and has no code on the lines between the body's
last `if` and `CloseFile`) or `c_num++;` (`CStats::LoadActionReactionStats`, `uint32 c_num` constant 0, lines
2071-2074 empty). The increment dies at InstCombine, but until then it keeps one block that every non-`continue`
pass goes through, so the header's other backedges are created only when SimplifyCFG folds that block, after the
`'#'`/`'\0'` switch: the switch's edge is the oldest use of the header, LoopSimplify's `insertUniqueBackedgeBlock`
puts the latch right after the test block (`BackedgeBlocks.back()`, in use-list order), and switch lowering then
compares `'#'` first because the latch is the next block (`SelectionDAGBuilder::lowerWorkItem` swaps the fall-through
cluster to the end). A constant-0 local the function never uses is the hint. Placed at the top of the body (before
the test) it changes nothing. (The earlier lead, an inner `while (*pLine == '#')` with a second `LoadLine`, was the
FAKEMATCH of #675.)
