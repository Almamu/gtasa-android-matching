**Symptom:** a block that most of a switch's cases reach (one copy) while two cases jump past it, and the
`default` reaches it too; ours duplicates the statement into each case.

**Try:** an outer `switch` with the skipped cases as `case 0: case 5: break;` and `default:` holding the inner
`switch` followed by the shared statement (`timer += CTimer::GetTimeElapsedInMilliseconds();` in
`CHud::DrawFadeState`).
