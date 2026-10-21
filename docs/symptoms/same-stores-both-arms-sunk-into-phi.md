**Symptom:** both arms of an `if`/`else` end with the same stores to different constants (`m_State = 2` / `m_State = 3`,
then the same time store); ours keeps the constant in a callee-saved register set early in each arm (`movs r6, #3`
before a call) and stores it once at the merge, while the original sets it right before the stores (`movs r3, #2`) and
only shares the tail at machine level.

**Try:** leave the first arm with `break` (or `return`) after its stores, so the two arms no longer meet in one block
and clang doesn't sink the stores into a phi. `CPedToPlayerConversations::Update`'s "no" reply to a positive opening.
