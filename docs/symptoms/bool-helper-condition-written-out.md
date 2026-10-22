**Symptom:** a `bool` helper in a condition or ternary (`vehicle.UsesTandemSeating() ? CAR_DOOR_LR : CAR_DOOR_RF`)
comes out with one shared `return` block and a select where the original returns straight from the first test
(`cmp r0, #9; itt eq; moveq r0, #0xb; bxeq lr`) and selects only on the second; or the blocks around it are laid out
differently.

**Try:** write the helper's body out at the call site: `(vehicle.GetBaseVehicleType() == VEHICLE_TYPE_BIKE ||
(vehicle.pHandling->mFlags & MF_TANDEM_SEATING)) ? CAR_DOOR_LR : CAR_DOOR_RF`. In
`CCarEnterExit::ComputeTargetDoorToExit` the DWARF lists `GetBaseVehicleType` but not `UsesTandemSeating`, which
points to it; in `ComputeTargetDoorToEnterAsPassenger` the DWARF does list `UsesTandemSeating` and still only the
written-out form matched (so the header's body may differ from the original's; **unconfirmed**, no other user of it
has been checked against the written-out form).
