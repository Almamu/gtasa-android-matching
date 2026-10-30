# Columns shifted by one: `if(` without a space

Family: 4.11

**Symptom:** a unit's line-table columns don't fit the usual `if (` layout (condition at tabs+5): every `if`
condition and `&&`/`||` column comes out one less than expected, so the column arithmetic points at the wrong
statement depth.

**Try:** assume the author wrote `if(` with no space (condition at tabs+4). In `Vehicles/Vehicle.cpp` this decoded
CanUseCameraHeightSetting (2056:29 and 2062:47 are the first `||` of two `if(...) return false;` tests) and
ScanAndMarkTargetForHeatSeekingMissile (10059:6 `if(plane)` at depth 2, 10061:18 `bLOS = plane->...`). Files of one
codebase differ: `Core/Pad.cpp` mixes both.
