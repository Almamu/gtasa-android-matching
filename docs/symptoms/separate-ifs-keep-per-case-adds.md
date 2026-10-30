# Separate `if`s keep each case's `time + N` out of a shared add

Family: 4.1

**Symptom:** a jump table whose cases store `CTimer::GetTimeInMilliseconds() + N` to the same field: in the
original each case keeps its own add (a constant that needs two `add.w` stays in its case, cases needing `movw`
share only the backend's tail-merged `add; str`); ours hoists one constant above the `tbb` (`movw; movt`) and all
cases share one add with a phi of constants (SimplifyCFG sank the adds out of a `switch` or `else if` chain).

**Try:** separate braced `if (Type == X) { ... }` statements, when the line table shows an `if (` row (column
tabs+5) and statements four lines apart. `CPickups::GenerateNewOne` (pickups.cpp) matched with them; a `switch`,
a `default: break;` and an `else if` chain all still sank the adds.
