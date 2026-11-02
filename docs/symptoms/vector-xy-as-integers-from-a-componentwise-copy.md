# Vector x/y loaded as integers from a component-wise copy

Family: 4.9

**Symptom:** The original loads a local CVector's x and y with one `ldrd` into core registers (z with a `vldr`) at
every copy into it, and turns them into floats with `vmov s, r` at each use (the bitcasts sit in the inlined
`operator-`'s scope); ours loads all three with `vldr`. Every copy into the vector does it, even whole-vector copies
from a member (`CenterOfDoorOne = Cams[ActiveCam].Source`).

**Try:** A component-wise copy of x and y somewhere into the same variable
(`CenterOfDoorOne.x = pTargetEntity->GetPosition().x; CenterOfDoorOne.y = pTargetEntity->GetPosition().y;`). The
module-level InstCombine (before the inliner) turns a float load only used by a store into an `i32` copy, and SROA
then picks `i32` for those slices (mixed float and integer accesses give the integer type), so all copies into them
load integers. z stays a float when nothing copies it that way. The columns show it: the first load's column is the
`.x` member after `GetPosition()`. `CCamera::CamControl`'s garage cameras (Camera.cpp 9249, 9286): idiff 0.945 to
0.960. Also look for a member that's never set on one path (`CenterOfDoorTwo`'s x/y there): an `if`/`else` whose
selects fold to the other arm's value is undefined data in the original, not an optimisation.
