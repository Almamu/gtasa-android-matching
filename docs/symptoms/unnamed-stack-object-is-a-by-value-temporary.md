# An out-parameter with no named local: the named one is the out-parameter

Family: 4.9

**Symptom:** a call's out-parameter (`CVector &`) seems to be a stack object the DWARF doesn't list (no
`dbg.declare`), while a named local the DWARF does list is built just before the call from an expression; a draft
needs an extra, unlisted local to match.

**Try:** check the call line of the inlined helpers in that expression (`tools/locals.py`): if they belong to the call's
line, not to the local's declaration, the expression is the call's by-value argument (a temporary) and the named local
is the out-parameter, declared without an initialiser. `CTaskSimpleGangDriveBy::AimGun` (#728):
`CVector vecStart; TheCamera.Find3rdPersonCamTargetVector(fRange, pPed->GetPosition() + CVector(0.0f, 0.0f, 0.7f),
vecStart, vecAimAt);` (`GetPosition` is inlined at the call's line 8648, `vecStart` declared at 8647); `tools/dwcmp.py
--frame` then places `vecStart` at the original's `sp+0x10`.
