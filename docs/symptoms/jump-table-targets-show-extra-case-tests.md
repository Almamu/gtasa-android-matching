# Jump table entries go to two places for cases that should share one

Family: 4.1

**Symptom:** an inlined `switch` (here `IsPunctuation`, all cases `return true`) has a jump table in the caller
whose entries go to two different blocks for cases the out-of-line copy treats alike. Ours sends them all to one
block and differs in size and layout. It is easy to read as "same code, other layout".

**Try:** decode the table (`tbb` targets are the table address + 2 × entry) and list which case values go where.
Here `'$'`, `'.'` and `':'` went to the normal width code instead of `return 20.0f`, so the caller tests them too.
The extra tests only fold into the inlined switch when they sit between the other `&&` operands and the inline call
(`UseFullSpacePuntuation == true && Character != '$' && ... && IsPunctuation(Character)` in `GetJapaneseWidth`).
Before the first operand, or as a nested `if` or `switch`, they stay as a separate bit test.
