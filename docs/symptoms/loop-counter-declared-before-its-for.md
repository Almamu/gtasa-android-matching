# A loop counter declared before its `for`

Family: 4.5

**Symptom:** a nested loop's counter in a register other than the original's, or the outer loop's back edge laid
out differently, while the loop bodies are otherwise identical. `tools/locals.py` gives the counter a declaration
line above the `for` (`307 local y`, `310 local x` in a block of its own), and the `for` line's first row has a
column just past `for(` (the init `x = ...`, not a declaration).

**Try:** declare the counter on its own line and assign it in the `for`: `int x; for (x = iLeft; x <= iRight; x++)`.
`CEntityScanner::ScanForEntitiesInRange` (PedIntelligence.cpp) matched once the inner `x` was declared that way, as
the outer `y` already was. The same shape is in the line table of `CPointRoute::From`/`Remove` (Route.h) and
`CDecisionMaker::SetDefault` (PedIntelligence.h), where it changed no code; it's the loop form of the
declare-then-assign shape in `assigned-vector-copy-keeps-its-loads-in-place.md`. A sweep for both
(2026-10-31-0703 journal) found that a declaration line with no code in the original but code in ours is a weak
signal on its own: 2 of about 250 variants helped.
