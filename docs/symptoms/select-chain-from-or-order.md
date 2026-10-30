# An || chain compiles to branches instead of a chain of conditional moves

Family: 4.2

**Symptom:** `if (a == '/' || a > '~' || a == '*' || a == '?') x = ' '; else x = a;` gives branches (SimplifyCFG
merges the equality tests with the loop's `!= 0` test into a switch) where the original has `mov r1, r3` and one
`cmp`/`moveq r1, #0x20` per test.

**Try:** put the range test first: `GxtCharToAsciiForSaveLoad` matched only with
`pU[I] > '~' || pU[I] == '/' || pU[I] == '*' || pU[I] == '?'` (one of the 24 orders), which keeps the equality tests
from being folded into a switch.
