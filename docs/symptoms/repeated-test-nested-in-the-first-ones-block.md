# A repeated test nested inside the first one's block, not after it

Family: 4.2

**Symptom:** a function tests the same condition twice in a row (`if (Item[Column][count][0]) { pick a colour }`, then
`if (Item[Column][count][0]) { print it }`) and ours matches but for registers all over a later stretch: a value that
the original keeps in a callee-saved register from the entry through a loop is split and spilled early, another
register is spilled around a block instead, and the hoisted GOT loads come out in another order. Two tells in the
original: the first test's false edge goes straight to the loop latch (ours goes to the second test), and the line
table puts the second `if` one tab deeper than the first (`if (` at tabs+5: column 9 against 8).

**Try:** put the second `if` inside the first one's block (`CMenuSystem::DisplayStandardMenu`, lines 557 and 594:
2384 against 2388 bytes until then, matching with it). Written after the block, clang makes the first test's false
edge a predecessor of the second test, so the shared colour tail is sunk and the re-test only threaded later, and
the block frequencies and live ranges the allocator sees differ. Hoisted GOT loads in another order (MachineLICM
walks the loop's dominator tree, last child first) are a hint that the CFG, not the allocator, differs.
