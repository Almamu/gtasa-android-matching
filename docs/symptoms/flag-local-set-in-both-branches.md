# Registers swap around a flag that decides a result

Family: 4.9

**Symptom:** close in shape but the result pointer and a flag live in other registers, with 4-byte encodings
throughout (28 bytes over); the line table has a test of the flag at the function's own depth after an if/else.

**Try:** a local initialised before the if/else, assigned in both branches (one from a call, one from a member), and
tested once afterwards (`bool bLOS = true; ... else if(plane) bLOS = plane->m_bLastHSMissileLOS; if(!bLOS)
pTarget = NULL;`) instead of a `pTarget = NULL` in each branch: ScanAndMarkTargetForHeatSeekingMissile in
`Vehicles/Vehicle.cpp`. The DWARF declares the local in the function's scope, which is the hint.
