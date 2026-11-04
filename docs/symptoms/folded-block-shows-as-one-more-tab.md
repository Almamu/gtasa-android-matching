# A block whose test folds away shows only as one more tab of depth

Family: 4.11

**Symptom:** a run of statements matches only with a dead workaround at a join (a `(void)(x - 1);` to get an
int-promoted value there, a cast to keep one subtraction from being shared), and the line table has no rows for the
lines before the run. The run's columns are one tab deeper than its neighbours: a statement's column, an `if (`
condition at tabs+5 or a macro at the start of the right-hand side sits one column further right than the same
statement one level up has.

**Try:** wrap the run in an `if` whose test is always true for the value's range and uses the value the workaround
stood in for, so InstCombine folds it after it has shaped the IR. `PickNextNodeToChaseCar`/`ToFollowPath`
(carctrl.cpp): the lane-change test and the `MIN`/`MAX` lane clamps sit in `if (LanesToChooseFrom >= 0) { ... }`
(LanesToChooseFrom comes from a 3-bit field). Both workarounds go, both match armv7, and `ToFollowPath` now matches
arm64 too, which no workaround did. A plain `{ }` block doesn't match: the test's int promotion of the Int16 is what
the join needs. `>= 0`, `> -1`, `< 8` and `<= 7` compile alike.
