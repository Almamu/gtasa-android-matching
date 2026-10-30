# A header inline that does too much

Family: 4.4

**Symptom:** one user of an inline has an extra test the original lacks (ours `ldr r1, [r0, #0x5a0]; cmp r1, #9`
before the inline's `pHandling` flag test), while other users match because the original has the same test there.

**Try:** check the inline's ranges with `tools/inline_code.py`: the extra test was outside the inlined range (its line
was `GetBaseVehicleType`'s, a separate inline), so it belongs to the callers' source, not to the inline's body.
`CVehicle::UsesTandemSeating` is just `pHandling->mFlags & MF_TANDEM_SEATING`; `CCarEnterExit`'s callers write
`GetBaseVehicleType() == VEHICLE_TYPE_BIKE || UsesTandemSeating()` (both inlines listed side by side in
`tools/locals.py`), and `CTaskComplexProstituteSolicit::IsTaskValid` calls it alone.
