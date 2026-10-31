# A min after a max: the original's second compare can't be written as a compare

Family: 4.2

**Symptom:** two selects follow each other: `iMax` with `cmp r1, r0; it hi`, then `iMin` with `cmp r0, r1; it hs`
in the original. Ours gives `it hi` for both, or fewer bytes. Every ternary spelling of `iMin` as a compare of the
two values gets canonicalised: InstCombine turns `uge` into `ult` with the arms swapped, and EarlyCSE or the backend
then shares `iMax`'s compare.

**Try:** derive the min from the max. In `CTaskComplexWander::UpdateDir` (TaskGoTo.cpp),
`const uint8 iMin = (iMax == m_iDir) ? iNewDir : m_iDir;` after `const uint8 iMax = (iNewDir > m_iDir) ? iNewDir :
m_iDir;` matched. InstCombine folds the equality with a select into the `hs` test the original has. The line table
showed it: line 3410 loads nothing (the values come from line 3409), and both conditions start at column 22, a `(`.
