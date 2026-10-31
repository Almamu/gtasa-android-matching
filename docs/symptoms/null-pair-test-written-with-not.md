# A two-pointer null test is written with `!`

Family: 4.2

**Symptom:** same code, but one test's blocks are laid out differently: after `movs r0, #1; orrs r1, sb, r8` the
original falls through into the next `else if` and branches away to the both-null block, ours the other way round
(`CEventHandler::HandleEvents`, 2 bytes). The original's line table gives the `orrs` the line of an earlier
`if (pAbortedTaskEventResponse)` (483:8) rather than the line of the both-null test (583).

**Try:** `if (!p && !q)` instead of `if (p == NULL && q == NULL)`. `!p` is emitted as the `icmp ne` of `if (p)`
plus a negation, so EarlyCSE shares the earlier test's compare (hence its line on the merged `orrs`), and the
branch weights and layout follow. That matched `HandleEvents` together with the two fixes in
`if-else-order-from-an-inlined-call-line.md`.
