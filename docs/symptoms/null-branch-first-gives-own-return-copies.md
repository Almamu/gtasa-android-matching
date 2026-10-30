# Early `return false` paths without their own `movs rN, #0`

Family: 4.2

**Symptom:** same size (or 4 bytes short): paths that end `...; m_flag = true; return false;` branch in ours to the
final `return false`'s `movs r6, #0` block, where the original sets `movs r6, #0` itself and branches straight to
`mov r0, r6` and the epilogue.

**Try:** check which arm of the enclosing `if` comes first in the line table. In `CTaskInteriorLieInBed::ProcessPed`
and `CTaskInteriorSitAtDesk::ProcessPed` the anim-start code (lines 1433-1475) comes before the anim-update code
(1481+), so the source is `if (m_pAnim == NULL) { if (!AreAnimsLoaded()) return false; ... } else { ... }`, not
`if (m_pAnim) { ... } else { ... }`; with that order both match. Separate `return false` statements and swapped
inner tests didn't help.
