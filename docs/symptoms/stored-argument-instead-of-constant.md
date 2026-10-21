**Symptom:** inside `if (b)` the original stores the argument's register (`strb r6, [r1]`) where ours materialises a
constant (`movs r0, #1; strb r0, [r1]`), making ours a few bytes longer.

**Try:** assign the variable itself, which is known true there: `if (bArgAlreadyReported) Crime.bAlreadyReported =
bArgAlreadyReported;` rather than `= true` (`CWanted::AddCrimeToQ`).
