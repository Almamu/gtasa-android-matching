# Register choice across a big function changes with a reference local

Family: 4.9

**Symptom:** A large function matches in structure, but most registers are shifted (`this` in `r8` where the
original has `sl`) and it is larger, even in parts far from the code that differs.

**Try:** Look for locals the DWARF lists that the draft doesn't declare, in particular references such as
`CVehiclePool &VehiclePool = CPools::GetVehiclePool();` and per-case flags (`bool bTouchingSomeOne`) inside a
`case { ... }` block. Declaring them as the DWARF says took `CPickup::Update` from 5748 to 5720 bytes and from
0.72 to 0.82 of its instructions aligned with the original. A flag that a second case reused had its own local in
the original.
