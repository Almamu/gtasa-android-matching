# Branches that fall out to one final `return` keep a cleanup-destination switch

Family: 4.2

**Symptom:** the original dispatches the end of an if/else-if chain (or a retry loop inside it) through a small
`ands rX, rY, #0xf` / `cmp #N` switch, with the blocks laid out around it and other registers; ours, with a `return`
in every branch, has none of it.

**Try:** let the branches that fail fall out of the chain to one shared `return -1;` at the end instead of returning
in place. Clang's cleanup-destination switch for the scopes survives because InstCombine narrows it to i4 through a
`trunc` that JumpThreading can't see through. Clue: no line-table entry for a `return` after the loop. Matched
`CCarCtrl::ChooseModel` (gang and cop branches), together with condition orders read off the columns.
