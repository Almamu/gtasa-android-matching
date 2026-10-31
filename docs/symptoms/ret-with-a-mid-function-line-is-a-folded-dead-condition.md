# A ret located mid-function is a folded dead condition

Family: 4.2

**Symptom:** every `ret` of the original carries a line inside the function (and a column of an operator), not its
closing brace, and its failure branches go to an early `return false` block where ours branch to the final return
block (a few `.w` branches, a few bytes). A function with several `return`s gets the closing brace's line on its
`ret`; a mid-function one is what SimplifyCFG's `SimplifyCondBranchToTwoReturns` leaves when a conditional branch has
a `return` on both sides (the new `ret` takes the branch's location). That early `ret` becomes the function's first
return block, the other returns merge into it, and tail merging then picks it. IR surgery that moves our return
block to where the line says confirms it.

**Try:** a dead conditional at that line whose two sides both `return false`, inside the block the line table puts it
in. If the DWARF also has a local with no location, a declared-but-unused local's lifetime cleanup keeps the return
block impure until inlining and the dead condition is folded away first; a dead store to that local on one side
keeps the sides apart until SROA removes it. `CAEPedSpeechAudioEntity::RequestPedConversation` (ret at 890:34 inside
`if (s_bPedConversationHappening)`, `CVector RelativePosition` with no location; FAKEMATCH #891, as the condition
itself is unknown).
