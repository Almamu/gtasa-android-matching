# A local the DWARF gives one constant although the code computes it: its other assignment folded into a select

Family: 4.11

**Symptom:** a local is `DW_AT_const_value` (or only constant location entries) in the original while the code
clearly returns or passes a computed value, and ours has no such local (the value returned directly) or an extra
register entry.

**Try:** keep the local with its constant initialiser and assign the computed value in an arm that SimplifyCFG
speculates (FoldTwoEntryPHINode drops the arm's `dbg.value`s, leaving only the constant). `CScripted2dEffects::
GetIndex` is `int index = -1; for (...) { if (p == pEffect) { index = i; break; } } return index;` (index const -1,
the two exits merged into one select at the `break`'s line); `CShadows::StoreShadowForVehicle`'s `bIsPlayerVehicle`
(const 0, its value passed to `StoreShadowToBeRendered`) is another, not matched yet. Statics whose type is plain
`float` with no location and listed before every local (`KillPedWithCar`'s `fScaleMass`...) are `static float`.
