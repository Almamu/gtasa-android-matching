# arm64 case order splits a tail-merged group

Family: 4.1

**Symptom:** arm64 only, armv7 matches. A switch whose cases share a body (`CLocalisation::SetNormalGame()`): the
original keeps the other cases' blocks before the join, one after the other, the last falling into it; ours puts the
shared block right before the join and the other cases after the `ret`. Same instructions, other layout.
`CMenuManager::InitialiseChangedLanguageSettings`: `-debug-only=block-placement` shows ours taking the join after the
tail-merged block as a `(CFG break)` candidate. Its frequency against the other cases' sits on the 4-to-1 limit of
`hasBetterLayoutPredecessor`'s backward check, so the rounding decides (how exactly: **unconfirmed**).

**Try:** enumerate the case groupings and the odd case's position (52 sources here, a few minutes with the debug
clang): which block survives the merge changes the frequencies. 8 of them gave the bytes, all with French between two
`SetNormalGame` groups. The labels' spacing up to the next call narrows it down (a merged body has line 0, the others
keep theirs).
