# A range check whose bound doesn't look written: two tests merged

Family: 4.2

**Symptom:** a `||` of a range test and an equality, every instruction right but the two compares in the other order.
Swapping the operands of the `||` or of the `&&` doesn't help.

**Try:** a range that ends one short, plus an equality for the last value: InstCombine merges them into the range you
see. `CPedType::PoliceDontCareAboutCrimesAgainstPedType` is `(GANG1..GANG10) || CRIMINAL || DEALER`, not
`(GANG1..DEALER) || CRIMINAL`. Look for a named range in the enum that stops just before the range's end.
