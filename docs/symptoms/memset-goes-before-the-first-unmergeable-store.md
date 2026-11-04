# A memset goes where the first unmergeable store was

Family: 4.3

**Symptom:** a run of zero stores becomes a `memset` call in both, but ours computes the address of a later
constant store before the call and keeps it in a callee-saved register (`add x20, x19, #0x18b` before `bl memset`,
an extra `stp x20, x19` in the prologue); the original computes it after the call. Nearby stores sit on the other
side of the call too.

**Try:** MemCpyOpt merges zero stores scanning forward and inserts the `memset` before the first store it can't
merge (a non-zero value), after that store's address computation. A chained assignment evaluates its right-hand
store first, so the scan stops one statement earlier: `CPlayerInfo::Clear` matched with `MaxHealth = MaxArmour =
100;` (line 167, both `=` from column 12) where the draft had two statements. Look for the line that has the
non-zero constant's store in the original.
