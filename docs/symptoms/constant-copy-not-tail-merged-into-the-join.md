# One arm keeps its own copy of a constant before the join

Family: 4.2

**Symptom:** an `if`/`else if` chain whose arms each set a local to a constant before joining: one arm of ours ends
`mov.w r9, #0x31; b join` where the original's arm branches into the middle of another arm's tail (`b` to that arm's
`mov.w r9, #0x31`), one instruction shorter, with the same size overall because of other differences.

**Try:** this is tail merging after register allocation: a one-instruction common tail is only merged into the block
that falls through into the join, which is the last arm in the source (IR block order). In `CPed::KillPedWithCar`
the original merged into the knock-up arm, which only became the fall-through when the knock-up and run-over arms
were swapped (`else if (!(cond)) { run over } else { knock up }`), against the line table, so the function went to
`config/nonmatching.csv` instead. Check with an IR experiment (move the arm's blocks to just before the join) before
searching source shapes.
