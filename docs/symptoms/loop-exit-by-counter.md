**Symptom:** inside a search loop the original reloads values (a pointer's fields, a position) on every iteration,
and its loop has a back edge from the "found" path; ours reuses the values loaded before the loop, is shorter and
leaves the loop straight from the found path.

**Try:** end the search by setting the counter past the bound (`Point = 32;`) instead of `break`
(`CWaterCannon::PushPeds`, in `wip/`): the found path then runs through the loop's increment and test, so the calls
on it make clang reload what the loop reads.
