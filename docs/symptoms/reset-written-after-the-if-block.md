# A value reset written after the block it belongs to

Family: 4.2

**Symptom:** the original ends with a small block like `vmov s28, s18; b <join>` (a jump-threaded assignment) and
uses a conditional `vldr` where ours keeps a member load alive across a branch and forms a select; registers differ
around it, sometimes the size too.

**Try:** move an assignment from the end of an `if (flag) { ... if (!other) x = 0; }` block to after it, as
`if (!flag || !other) x = 0;` (the same logic when `x` is already 0 without the flag). The join block gets a
three-way phi and the IfConverter makes the original's code. `CAEVehicleAudioEntity::ProcessPlayerJet` (760 to 752
bytes), `ProcessPlayerProp` and `ProcessDummyProp` (the stall volume reset).
