# A member computed in a local vector's component and stored once

Family: 4.3

**Symptom:** the draft stores a stack vector's component (`vecTargetCoords.z = ...; if (...) vecTargetCoords.z +=
...;`) right after computing it and again after the `if`, adding a spill; the original keeps the value in a register
through the `if` and stores it once, on a later line whose column is the `=` of `vecTargetCoords.z = ...`. The DWARF
lists an otherwise unexplained local `CVector` with no location.

**Try:** compute into the unused local's component and assign it on the later line (`vecCamTargetPosZ.z = ...; if
(FOV < 70.0f) vecCamTargetPosZ.z += ...; vecTargetCoords.z = vecCamTargetPosZ.z;` in `CCam::Process_AimWeapon`,
lines 2058-2062: the columns of `=` and `+=` fit the 18-character `vecCamTargetPosZ.z`).
