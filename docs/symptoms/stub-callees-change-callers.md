# Callers measured against empty stubs of the same unit

Family: 4.4

**Symptom:** a function that calls others of its own unit loses calls, arguments or reloads (`JoinCarWithRoadAccordingToMission`
104 bytes instead of 190; `GenerateOneEmergencyServicesCar` folded to 24 bytes) while the callees are still empty
stubs, or passes undefined registers for arguments a stub ignores.

**Try:** while drafting, leave callees not drafted yet undefined (only declared), as an external call is what the
original's caller saw; a stand-in body must be `noinline` and use every parameter. A virtual with an empty in-class body
isn't opaque either (it's inlined). Dead-argument elimination works across the unit: the original never stores
`PickNextNodeToChaseCar`'s fifth (stack) argument at its call sites, because the callee never reads it.
