**Symptom:** a block re-tests a condition (`cmp r1, #4`) that one of its predecessors already established; ours
threads that edge past the test (jump threading), the original doesn't, so the blocks are laid out differently.

**Try:** small changes to the condition that leads there: `CDarkel::Update` matched with `TimeLeft < 1` and
`!CWorld::Players[1].pPed` instead of `TimeLeft <= 0` and `== NULL` in
`if ((TimeLimit >= 0 && TimeLeft < 1) || (Status == 4 && !CWorld::Players[1].pPed))`.
