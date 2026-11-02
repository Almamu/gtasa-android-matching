# Named constants with no location

Family: 4.11

**Symptom:** `dwcmp --loclists` lists function-level constants (`AE_FOG_HORN_VOLUME`, `fFogHornRadiusSqr`, ...) with
location lists or `const=` values in ours and nothing (`-`, no location and no `DW_AT_const_value`) in the original.

**Try:** declare them `static const`: a function-scope static that the compiler folds away keeps its DIE but loses
its location, which is what the original shows. Plain `const` locals get a `DW_AT_const_value` or a constant
location list. `CAEGlobalWeaponAudioEntity::ServiceAmbientGunFire` (the bytes don't change).
