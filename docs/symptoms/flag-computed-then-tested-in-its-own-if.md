# A flag computed from one test, then tested in an if of its own

Family: 4.8

**Symptom:** 12 bytes short; the original if-converts the vehicle-type test (`cmp r2, #9; itt ne; ldrne; cmpne r2,
#2; bne`) and sends the "no" case to a block of its own, where ours branches twice to the shared `bForceFront =
false` block (`CGroupEventHandler::ComputeResponseLeaderEnteredCar`). The DWARF gives `bForceFront`
`DW_AT_const_value (0)` though it is set to 1 on one path, and the type test's branch has the line of an `if` at the
same depth as the enclosing `if (CountMembersExcludingLeader() == 1)` (1809:9 and 1802:9).

**Try:** compute the flag, then test it: `bForceFront = base != BIKE && type != QUADBIKE;` inside the count test,
then `if (bForceFront) { if (<someone else in the front seat>) bForceFront = false; }`. The computed value's debug
value is lost, leaving the const 0. The passenger check's columns (35 for the first `&&`, 124/127 for the `||`)
spelled it negated: `pPassengers[0] && pPassengers[0]!=pFollower && (IsMember(pPassengers[0]) ||
pPassengers[0]->bDontDragMeOutCar)`. Same size afterwards; what's left is scheduling.
