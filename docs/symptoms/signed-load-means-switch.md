# ldrsb before a bit-test means a switch, ldrb an `||` chain

Family: 4.1

**Symptom:** a test of a signed byte field against several values: the original loads it with `ldrsb` and does
`cmp #6; bhi; lsl; tst #mask` (or the reverse: ours `ldrsb`, the original `ldrb`).

**Try:** a `switch` on the field gives the sign-extended load (`switch (DrivingMode) { case 0: case 1: case 4: case
6: ... }` in `CCarCtrl::SteerPlayerWhilstCruising`); an `==`/`!=` chain (`Mission != N && ...`, `PickNextNodeToChaseCar`)
gives `ldrb`. Both appear in one function.
