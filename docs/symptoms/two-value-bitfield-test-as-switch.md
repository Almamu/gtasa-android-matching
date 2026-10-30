# Two-value field test: switch gives the mask compare

Family: 4.1

**Symptom:** `SpecialFunction == 8 || SpecialFunction == 9` gives `(x | 1) == 9` and a conditional store in ours;
the original has `(x & 0xe) == 8` and a select-store.

**Try:** a `switch` with the two case labels (`case SPECIAL_DRIVE_THROUGH: case SPECIAL_DRIVE_THROUGH_WINDOW:`), in
`CCarCtrl::PickNextNodeAccordingStrategy`.
