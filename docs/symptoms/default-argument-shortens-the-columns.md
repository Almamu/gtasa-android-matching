# A call's columns are shorter than its spelling: a default argument

Family: 4.11

**Symptom:** On one source line, the original's line table puts a second call (or the `&&`/`||` after a call) a
fixed number of columns earlier than our spelling allows: `FindPlayerPed(-1) ? FindPlayerPed(-1)->...` needs 20
columns between the two calls, the original has 18; in `if (FindPlayerPed(-1) && ...)` the `&&` is 2 columns early.

**Try:** The original leaves out an argument the declaration gives a default: `FindPlayerPed()` with
`CPlayerPed *FindPlayerPed(Int32 Player = -1);` in `player.h` (`CStats::ConstructStatLine`, lines 1351 and 1363).
The code is the same either way, so only the columns tell; count from a token whose column is certain (a call's
start, an operator) and check the difference against each spelling.
