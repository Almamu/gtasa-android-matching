# Arms that end in line 0 rows, then a real line: the rest is after the join

Family: 4.11

**Symptom:** registers only, in code after two `if`/`else if` arms: the tail both arms share has `file:0` rows (merged by
branch folding), and the next rows have a real line, with a column at a shallower depth than the arms'. Ours repeats
that statement in each arm, and a value and a select tie for a register (s9 and s15 swapped, `Process_M16_1stPerson`).

**Try:** write it once after the arms, with the variable zeroed on the path that takes neither, so it's threaded past:
`else fTargetDiff = 0.0f; if (fTargetDiff != 0.0f) Beta += ...;` (6291:7, depth 2, where the arms' statements are at
depth 3). The two live ranges get the lengths the original's have.
