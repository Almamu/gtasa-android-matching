# Two cases calling the same function leave a line-0 call and the original's block frequencies

Family: 4.1

**Symptom:** Register allocation differs well before a `switch` (here a stack argument loaded early and kept in a
callee-saved register instead of reloaded at its use), and IR surgery finds a branch weight that fixes it (a
`__builtin_expect` on an earlier test, or `!prof` on the switch), though nothing in the source would set one. In the
original's line table, one of the switch's call blocks has no row of its own: it sits in a line-0 run from the
switch's compares to its branch, while ours carries the call's line.

**Try:** Give each case label sharing that call its own copy of the call (`case A: f(); break; ... case B: f();
break;`). The switch then has a successor per case, so instruction selection and the register allocator see other
block frequencies; branch folding merges the identical call blocks after allocation, which leaves the merged call
with line 0. `CCarCtrl::SetCoordsOfScriptCar` (#808) matched armv7 and arm64 this way without its `__builtin_expect`:
`case VEHICLE_TYPE_CAR:` and `case VEHICLE_TYPE_TRAILER:` each call `CAutomobile::PlaceOnRoadProperly`. The line
distances from the `switch` to the calls after it tell where the copy goes (and whether there was a `default`).
