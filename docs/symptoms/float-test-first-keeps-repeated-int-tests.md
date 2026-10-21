**Symptom:** the original tests the same integer twice (`cbnz r1, ...` then `cbz r1, ...`), each time followed by a
float compare against a constant it loads again; ours tests the integer once and branches to one of the two float
compares.

**Try:** put the float comparison first in each `&&`: `if (GetZ() >= 950.0f && CGame::currArea == AREA_MAIN_MAP)`
and `if (GetZ() < 950.0f && CGame::currArea != AREA_MAIN_MAP)` (`CCarGenerator::CheckIfWithinRangeOfAnyPlayers`).
With the integer first, jump threading merges the two tests.
