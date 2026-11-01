# Columns that don't fit a condition are often operators written without spaces

Family: 4.11

**Symptom:** a long condition's `&&`/`||` columns (`tools/lines.py --cols`) are a few characters short of what the
draft's text gives, so the terms look like they're in another order or nesting, and an earlier pass ruled out the
right shape (`CPed::PositionPedOutOfCollision`: "the columns rule out `if(!bDone && ...)`").

**Try:** recount with `==`/`!=` written without spaces (the game's sources mix both styles, even within one line):
`\t\tif(!bDone && pTestVehicle->GetBaseVehicleType()==VEHICLE_TYPE_BIKE && (nDoor==CAR_DOOR_LF || ...))` puts the
second `&&` at 70 and the `||` at 93, as the original has; with that shape (a separate `if`, not the `else if` the
spaced count suggested) the function matched. Count the gap between two known columns: in
`CPed::PreRenderAfterTest`'s neck-blood test the 23 characters between two `&&`s are `GetPedState()!=PED_DEAD` and the
26 after the next `!m_nPedFlags.bIsDyingStuck`, which gave the terms' source order (the draft had them swapped).
