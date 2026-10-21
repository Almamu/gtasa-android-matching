**Symptom:** the original tests a value against two bounds with two branches (`cmp r0, #3000; blo`, `cmp r0, #10999;
bhi`); ours folds them into one range check (`subw r0, r0, #3000; lsrs r0, r0, #6; cmp r0, #0x7c`) and is shorter.

**Try:** nest the second bound with the next condition so the two compares never meet in one `&&`:
`if (TimeExpired >= 3000) { if (TimeExpired < 11000 && pStartMessage) ... }` (`CDarkel::DrawMessages`). Nested
ifs with the second bound alone, `<=`, or an empty `if`/`else if` chain all still fold.
