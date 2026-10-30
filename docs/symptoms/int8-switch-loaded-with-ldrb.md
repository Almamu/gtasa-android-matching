# An Int8 switch the original loads with ldrb

Family: 4.7

**Symptom:** a `switch` on an `Int8` (`signed char`) member loads it with `ldrb` in the original and `ldrsb` in ours;
everything else matches. Other switches on the same member in the same unit use `ldrsb` in both.

**Try:** unresolved. `switch ((UInt8)member)` matches, but contradicts the DWARF's type, so it is a FAKEMATCH
(`CAEVehicleAudioEntity::JustGotInVehicleAsDriver`, `JustGotOutOfVehicleAsDriver` on `VehicleAudioType`,
`ProcessDummyStateTransition` on `m_State`). Related: a range test written `x == 0 || x == 1` gives `ldrb` and an
unsigned `bhi`, `x <= 1` gives `ldrsb` and `bgt` (`UpdateParameters`), so a shape that lets InstCombine narrow the
switch to the low byte is the thing to look for.
