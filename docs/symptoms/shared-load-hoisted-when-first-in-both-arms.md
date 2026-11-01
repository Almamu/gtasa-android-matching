# A global loaded once before a branch in the original, in each arm in ours

Family: 4.2

**Symptom:** the original loads a setting (`MobileSettings::Get(MS_Shadows)`) once, before a branch, and both arms
compare it; ours loads it again in each arm (two GOT loads, 8 to 12 bytes longer).

**Try:** make the load the first thing evaluated in both arms. SimplifyCFG only hoists instructions that start both
successors of a branch: in `CPed::PreRenderAfterTest` (#154) `!m_nPedFlags.bInVehicle || (leavingCar &&
MobileSettings::Get(MS_Shadows) == 2)` tests `leavingCar` first in one arm; `(MobileSettings::Get(MS_Shadows) == 2 &&
leavingCar)` (the `&&` at the line's column 75) lets the load move up. Check the `&&`'s column before swapping.
