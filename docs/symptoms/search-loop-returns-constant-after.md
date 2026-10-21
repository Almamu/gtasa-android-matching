**Symptom:** a search loop that returns the index it found returns a constant after the loop in the original
(`movs r0, #0x76` on the fall-through, a separate `adds r0, r6, #1` on the found path); ours shares one return of
the index and is a few bytes shorter.

**Try:** return the constant after the loop rather than the loop variable: `return (AssocGroupId)118;`
(`CAnimManager::GetFirstAssocGroup`).
