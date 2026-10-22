**Symptom:** the original ends with arithmetic and stores into a stack local that's never read again (a
`Multiply3x3` result copied to the stack, then `+= GetPosition()` stored back); ours drops the stores, and the
arithmetic with them, because the local was promoted to registers.

**Try:** store into a local whose address already escaped (one passed by reference to a call), not a fresh one:
`vecLocalSeatPosition = Multiply3x3(vehicle.GetMatrix(), vecLocalSeatPosition); vecLocalSeatPosition +=
vehicle.GetPosition();` instead of computing an unused `vecPositionOfCar` (`CCarEnterExit::GetPositionToOpenCarDoor`).
The stack slot it uses can be shared with temporaries from before its first store (stack colouring starts a
lifetime at the first use), so another variable's slot in the listing doesn't rule it out.
